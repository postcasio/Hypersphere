#include "JSHelper2.h"

#include <assimp/types.h>
#include <js/Array.h>
#include <js/ArrayBuffer.h>
#include <js/SharedArrayBuffer.h>
#include <js/experimental/TypedData.h>

#include "../Application.h"
#include "Api/Math/IVec2.h"
#include "Api/Math/IVec3.h"
#include "Api/Math/IVec4.h"
#include "Api/Math/Vec2.h"
#include "Api/Math/Vec3.h"
#include "Api/Math/Vec4.h"
#include "Api/Math/Mat3.h"
#include "Api/Math/Mat4.h"
#include "Api/Math/Quat.h"
#include "Api/Math/UVec2.h"
#include "Api/Math/UVec3.h"
#include "Api/Math/UVec4.h"

namespace HS::Script
{
    // Primitive parsing
    bool JSHelper2::ReadInt32(JSContext* cx, JS::HandleValue val, i32& out)
    {
        if (val.isInt32())
        {
            out = val.toInt32();
            return true;
        }
        return JS::ToInt32(cx, val, &out);
    }

    bool JSHelper2::ReadUint32(JSContext* cx, JS::HandleValue val, u32& out)
    {
        if (val.isNumber())
        {
            u32 tmp = 0;
            if (!JS::ToUint32(cx, val, &tmp)) return false;
            out = tmp;
            return true;
        }
        return JS::ToUint32(cx, val, &out);
    }

    bool JSHelper2::ReadInt64(JSContext* cx, JS::HandleValue val, i64& out)
    {
        if (val.isInt32())
        {
            out = val.toInt32();
            return true;
        }

        i32 tmp = 0;

        if (!JS::ToInt32(cx, val, &tmp))
        {
            return false;
        }

        out = static_cast<i64>(tmp);
        return true;
    }

    bool JSHelper2::ReadUint64(JSContext* cx, JS::HandleValue val, u64& out)
    {
        u32 tmp = 0;
        if (val.isNumber())
        {
            if (!JS::ToUint32(cx, val, &tmp)) return false;
            out = tmp;
            return true;
        }

        if (!JS::ToUint32(cx, val, &tmp))
        {
            return false;
        }
        out = tmp;
        return true;
    }

    bool JSHelper2::ReadFloat(JSContext* cx, JS::HandleValue val, f32& out)
    {
        if (val.isNumber())
        {
            f64 tmp = 0.0;
            if (!JS::ToNumber(cx, val, &tmp)) return false;
            out = static_cast<f32>(tmp);
            return true;
        }
        f64 tmp;
        if (!JS::ToNumber(cx, val, &tmp)) return false;
        out = static_cast<f32>(tmp);
        return true;
    }

    bool JSHelper2::ReadDouble(JSContext* cx, JS::HandleValue val, f64& out)
    {
        return JS::ToNumber(cx, val, &out);
    }

    bool JSHelper2::ReadBool(JSContext* cx, JS::HandleValue val, bool& out)
    {
        out = JS::ToBoolean(val);
        return true;
    }

    bool JSHelper2::ReadString(JSContext* cx, JS::HandleValue val, string& out)
    {
        JS::RootedString s(cx);
        if (val.isString())
        {
            s.set(val.toString());
        }
        else
        {
            s.set(JS::ToString(cx, val));
        }

        size_t len = JS::GetStringLength(s);
        out.resize(len);
        JS::UniqueChars utf8 = JS_EncodeStringToUTF8(cx, s);
        if (!utf8) return false;
        out.assign(utf8.get());
        return true;
    }

    bool JSHelper2::ReadStringArray(JSContext* cx, JS::HandleValue val, vector<string>& out)
    {
        JS::RootedObject obj(cx, val.toObjectOrNull());
        bool isArray = false;
        if (!JS::IsArrayObject(cx, obj, &isArray) || !isArray) return false;
        u32 len = 0;
        if (!JS::GetArrayLength(cx, obj, &len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, obj, i, &v)) return false;

            string item;
            if (!JSHelper2::ReadString(cx, v, item)) return false;
            out.emplace_back(std::move(item));
        }
        return true;
    }

    bool JSHelper2::ReadFloatArray(JSContext* cx, JS::HandleValue val, vector<f32>& out)
    {
        JS::RootedObject obj(cx, val.toObjectOrNull());
        u32 len = 0;
        if (!JS::GetArrayLength(cx, obj, &len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, obj, i, &v)) return false;
            if (v.isUndefined()) return false;
            f64 num;
            if (!JS::ToNumber(cx, v, &num)) return false;
            out.emplace_back(static_cast<f32>(num));
        }
        return true;
    }

    // Arg parsers
    bool JSHelper2::ReadArgInt32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i32& out)
    {
        if (idx >= argv.length()) return false;
        return ReadInt32(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUint32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u32& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUint32(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgInt64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i64& out)
    {
        if (idx >= argv.length()) return false;
        return ReadInt64(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUint64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u64& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUint64(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgFloat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f32& out)
    {
        if (idx >= argv.length()) return false;
        return ReadFloat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgDouble(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f64& out)
    {
        if (idx >= argv.length()) return false;
        return ReadDouble(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgBool(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, bool& out)
    {
        if (idx >= argv.length()) return false;
        return ReadBool(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgFloatArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vector<f32>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadFloatArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgDoubleArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vector<f64>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadDoubleArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgString(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, std::string& out)
    {
        if (idx >= argv.length()) return false;
        return ReadString(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgStringArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                       vector<std::string>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadStringArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec2& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec3& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec4& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec2& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec3& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec4& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec2& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec3& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec4& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadUVec4(cx, argv[idx], out);
    }


    bool JSHelper2::ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat3& out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat4& out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, quat& out)
    {
        if (idx >= argv.length()) return false;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalInt32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i32& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadInt32(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUint32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u32& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUint32(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalInt64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i64& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadInt64(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUint64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u64& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUint64(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalFloat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f32& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadFloat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalDouble(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f64& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadDouble(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalBool(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, bool& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadBool(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalString(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, std::string& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadString(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalStringArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                               vector<std::string>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadStringArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec2& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec3& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec4& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec2& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec3& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec4& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec2& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec3& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec4& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadIVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec2(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadUVec4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat3& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat4& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, quat& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat3(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadMat4(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadQuat(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadInt32(cx, v, out);
    }

    bool JSHelper2::ReadPropUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUint32(cx, v, out);
    }

    bool JSHelper2::ReadPropInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadInt64(cx, v, out);
    }

    bool JSHelper2::ReadPropUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUint64(cx, v, out);
    }

    bool JSHelper2::ReadPropFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadFloat(cx, v, out);
    }

    bool JSHelper2::ReadPropDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadDouble(cx, v, out);
    }

    bool JSHelper2::ReadPropBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadBool(cx, v, out);
    }

    bool JSHelper2::ReadPropFloatArray(JSContext* cx, JS::HandleObject obj, const char* name, vector<f32>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadFloatArray(cx, v, out);
    }

    bool JSHelper2::ReadPropDoubleArray(JSContext* cx, JS::HandleObject obj, const char* name, vector<f64>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadDoubleArray(cx, v, out);
    }

    bool JSHelper2::ReadPropArrayBufferOrView(JSContext* cx, JS::HandleObject obj, const char* name,
                                              std::span<u8>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadArrayBufferOrView(cx, v, out);
    }

    bool JSHelper2::ReadPropString(JSContext* cx, JS::HandleObject obj, const char* name, std::string& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadString(cx, v, out);
    }

    bool JSHelper2::ReadPropStringArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                        vector<std::string>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadStringArray(cx, v, out);
    }

    bool JSHelper2::ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, ivec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, ivec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, ivec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, uvec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, uvec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, uvec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, mat3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, mat4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, quat& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadQuat(cx, v, out);
    }

    bool JSHelper2::ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadQuat(cx, v, out);
    }

    bool JSHelper2::ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadQuat(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadInt32(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUint32(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadInt64(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUint64(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadFloat(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadDouble(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadBool(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalString(JSContext* cx, JS::HandleObject obj, const char* name, std::string& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadString(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalStringArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                                vector<std::string>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadStringArray(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name, ivec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name, ivec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name, ivec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name, uvec2& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name, uvec3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name, uvec4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name, mat3& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name, mat4& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name, quat& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadQuat(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat3(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadQuat(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadMat4(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadQuat(cx, v, out);
    }

    // Optional function/property variants
    bool JSHelper2::ReadArgOptionalFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                            JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadFunction(cx, argv[idx], out);
    }

    bool JSHelper2::ReadSetterArgOptionalFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                                  JS::Heap<JSObject*>& out)
    {
        out = nullptr;

        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadFunction(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropOptionalFunction(JSContext* cx, JS::HandleObject obj, const char* name,
                                             JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadFunction(cx, v, out);
    }

    bool JSHelper2::SetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleValue value)
    {
        return JS_SetProperty(cx, obj, name, value);
    }

    bool JSHelper2::SetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool value)
    {
        JS::RootedValue v(cx, JS::BooleanValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32 value)
    {
        JS::RootedValue v(cx, JS::Int32Value(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::SetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string_view value)
    {
        JS::RootedString s(cx, CreateString(cx, value));
        if (!s) return false;
        JS::RootedValue v(cx, JS::StringValue(s));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper2::ReadFunction(JSContext* cx, JS::HandleValue val, JS::MutableHandleObject out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        if (!JS::IsCallable(obj)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadFunction(JSContext* cx, JS::HandleValue val, JS::Heap<JSObject*>& out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        if (!JS::IsCallable(obj)) return false;
        out = obj;
        return true;
    }

    bool JSHelper2::ReadArgFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                    JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadFunction(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropFunction(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadFunction(cx, v, out);
    }

    bool JSHelper2::ReadArray(JSContext* cx, JS::HandleValue val, JS::MutableHandleObject out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        bool isArray = false;
        if (!JS::IsArrayObject(cx, obj, &isArray) || !isArray) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadArray(JSContext* cx, JS::HandleValue val, JS::Heap<JSObject*>& out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        bool isArray = false;
        if (!JS::IsArrayObject(cx, obj, &isArray) || !isArray) return false;
        out = obj;
        return true;
    }

    bool JSHelper2::ReadArgArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return false;
        return ReadArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropArray(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadArray(cx, v, out);
    }

    bool JSHelper2::ReadPropArray(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadArray(cx, v, out);
    }

    // Optional variants: return true if missing/undefined, else validate as array
    bool JSHelper2::ReadArgOptionalArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadArgOptionalArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadArray(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropOptionalArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadArray(cx, v, out);
    }

    bool JSHelper2::ReadPropOptionalArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadArray(cx, v, out);
    }

    bool JSHelper2::ReadDoubleArray(JSContext* cx, JS::HandleValue val, vector<f64>& out)
    {
        JS::RootedObject obj(cx, val.toObjectOrNull());
        u32 len = 0;
        if (!JS::GetArrayLength(cx, obj, &len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, obj, i, &v)) return false;
            if (v.isUndefined()) return false;
            f64 num;
            if (!JS::ToNumber(cx, v, &num)) return false;
            out.emplace_back(num);
        }
        return true;
    }

    bool JSHelper2::ReadUint32Array(JSContext* cx, JS::HandleValue val, vector<u32>& out)
    {
        JS::RootedObject obj(cx, val.toObjectOrNull());
        u32 len = 0;
        if (!JS::GetArrayLength(cx, obj, &len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, obj, i, &v)) return false;
            if (v.isUndefined()) return false;
            u32 num;
            if (!JS::ToUint32(cx, v, &num)) return false;
            out.emplace_back(num);
        }
        return true;
    }

    // Convenience readers for wrapper objects
    bool JSHelper2::ReadVec2(JSContext* cx, JS::HandleObject obj, vec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::Vec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        out = wrapper->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadIVec2(JSContext* cx, JS::HandleObject obj, ivec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::IVec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        const auto v = wrapper->GetData()->Value;
        out = ivec2{static_cast<i32>(v.x), static_cast<i32>(v.y)};
        return true;
    }

    bool JSHelper2::ReadUVec2(JSContext* cx, JS::HandleObject obj, uvec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::UVec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        const auto v = wrapper->GetData()->Value;
        out = uvec2{static_cast<u32>(v.x), static_cast<u32>(v.y)};
        return true;
    }

    bool JSHelper2::ReadVec2(JSContext* cx, JS::HandleValue value, vec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec2(cx, obj, out);
    }

    bool JSHelper2::ReadVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Vec2::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadVec2(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadIVec2(JSContext* cx, JS::HandleValue value, ivec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec2(cx, obj, out);
    }

    bool JSHelper2::ReadIVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::IVec2::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadIVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadIVec2(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadUVec2(JSContext* cx, JS::HandleValue value, uvec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec2(cx, obj, out);
    }

    bool JSHelper2::ReadUVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::UVec2::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadUVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadUVec2(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadVec3(JSContext* cx, JS::HandleObject obj, vec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec3::Clasp, nullptr)) return false;
        auto* w = Api::Vec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadIVec3(JSContext* cx, JS::HandleObject obj, ivec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec3::Clasp, nullptr)) return false;
        auto* w = Api::IVec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = ivec3{(i32)v.x, (i32)v.y, (i32)v.z};
        return true;
    }

    bool JSHelper2::ReadUVec3(JSContext* cx, JS::HandleObject obj, uvec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec3::Clasp, nullptr)) return false;
        auto* w = Api::UVec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = uvec3{(u32)v.x, (u32)v.y, (u32)v.z};
        return true;
    }

    bool JSHelper2::ReadVec3(JSContext* cx, JS::HandleValue value, vec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec3(cx, obj, out);
    }

    bool JSHelper2::ReadVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Vec3::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadVec3(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadIVec3(JSContext* cx, JS::HandleValue value, ivec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec3(cx, obj, out);
    }

    bool JSHelper2::ReadIVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::IVec3::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadIVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadIVec3(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadUVec3(JSContext* cx, JS::HandleValue value, uvec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec3(cx, obj, out);
    }

    bool JSHelper2::ReadUVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::UVec3::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadUVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadUVec3(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadVec4(JSContext* cx, JS::HandleObject obj, vec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec4::Clasp, nullptr)) return false;
        auto* w = Api::Vec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadIVec4(JSContext* cx, JS::HandleObject obj, ivec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec4::Clasp, nullptr)) return false;
        auto* w = Api::IVec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = ivec4{(i32)v.x, (i32)v.y, (i32)v.z, (i32)v.w};
        return true;
    }

    bool JSHelper2::ReadUVec4(JSContext* cx, JS::HandleObject obj, uvec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec4::Clasp, nullptr)) return false;
        auto* w = Api::UVec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = uvec4{(u32)v.x, (u32)v.y, (u32)v.z, (u32)v.w};
        return true;
    }

    bool JSHelper2::ReadVec4(JSContext* cx, JS::HandleValue value, vec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec4(cx, obj, out);
    }

    bool JSHelper2::ReadVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Vec4::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadVec4(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadIVec4(JSContext* cx, JS::HandleValue value, ivec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec4(cx, obj, out);
    }

    bool JSHelper2::ReadIVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::IVec4::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadIVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadIVec4(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadUVec4(JSContext* cx, JS::HandleValue value, uvec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec4(cx, obj, out);
    }

    bool JSHelper2::ReadUVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::UVec4::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadUVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadUVec4(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadMat3(JSContext* cx, JS::HandleObject obj, mat3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Mat3::Clasp, nullptr)) return false;
        auto* w = Api::Mat3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadMat3(JSContext* cx, JS::HandleValue value, mat3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadMat3(cx, obj, out);
    }

    bool JSHelper2::ReadMat4(JSContext* cx, JS::HandleObject obj, mat4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Mat4::Clasp, nullptr)) return false;
        auto* w = Api::Mat4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadMat4(JSContext* cx, JS::HandleValue value, mat4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadMat4(cx, obj, out);
    }

    bool JSHelper2::ReadQuat(JSContext* cx, JS::HandleObject obj, quat& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Quat::Clasp, nullptr)) return false;
        auto* w = Api::Quat::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper2::ReadQuat(JSContext* cx, JS::HandleValue value, quat& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadQuat(cx, obj, out);
    }

    bool JSHelper2::ReadMat3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Mat3::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadMat3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadMat3(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadMat4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadMat4(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }

    bool JSHelper2::ReadQuat(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out)
    {
        JS::RootedObject rooted(cx, nullptr);

        if (!ReadQuat(cx, value, &rooted)) return false;
        out = rooted;
        return true;
    }


    bool JSHelper2::ReadMat4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Mat4::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadQuat(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        if (!JS_InstanceOf(cx, obj, &Api::Quat::Clasp, nullptr)) return false;
        out.set(obj);
        return true;
    }

    bool JSHelper2::CallFunction(JSContext* cx, JS::HandleObject funcObj,
                                 const JS::HandleValueArray& argv, JS::MutableHandleValue rval)
    {
        if (!JS::IsCallable(funcObj))
        {
            rval.setUndefined();
            return true;
        }

        JS::RootedValue func(cx, JS::ObjectValue(*funcObj));
        if (!JS::Call(cx, JS::UndefinedHandleValue, func, argv, rval))
        {
            Application::Instance().GetScriptHost().ReportAndClearException();

            return false;
        }

        return true;
    }

    bool JSHelper2::CallFunction(JSContext* cx, JS::Heap<JSObject*>& funcObj, const JS::HandleValueArray& argv,
                                 JS::MutableHandleValue rval)
    {
        JS::RootedObject fnObj(cx, funcObj);
        return CallFunction(cx, fnObj, argv, rval);
    }

    bool JSHelper2::CallSuperMethod(JSContext* cx,
                                    JS::HandleObject thisObj,
                                    JS::HandleObject protoObj,
                                    const char* name,
                                    JS::HandleValueArray args,
                                    JS::MutableHandleValue rval)
    {
        JS::RootedValue funVal(cx);
        if (!JS_GetProperty(cx, protoObj, name, &funVal))
            return false;

        if (!funVal.isObject() || !JS::IsCallable(&funVal.toObject()))
        {
            JS_ReportErrorUTF8(cx, "Super method '%s' not callable", name);
            return false;
        }

        if (!JS_CallFunctionValue(cx, thisObj, funVal, args, rval))
        {
            Application::Instance().GetScriptHost().ReportAndClearException();

            return false;
        }

        return true;
    }

    bool JSHelper2::CallMethod(JSContext* cx, JS::HandleObject obj, const char* name,
                               const JS::HandleValueArray& argv, JS::MutableHandleValue rval)
    {
        JS::RootedValue prop(cx);
        if (!JS_GetProperty(cx, obj, name, &prop)) return false; // property lookup failed with JS error
        if (prop.isUndefined() || !prop.isObject())
        {
            // Missing or not an object (not callable) — treat as no-op
            rval.setUndefined();
            return true;
        }

        // Accept function values (callable objects)
        JS::RootedObject funcObj(cx, &prop.toObject());
        if (!JS::IsCallable(funcObj))
        {
            rval.setUndefined();
            return true;
        }

        if (!JS::Call(cx, obj, prop, argv, rval))
        {
            Application::Instance().GetScriptHost().ReportAndClearException();

            return false;
        }

        return true;
    }

    bool JSHelper2::ResolveValue(JSContext* cx, JS::HandleValue value, JS::MutableHandleValue out)
    {
        // If value is an object and callable, call it with no arguments and return the result.
        if (value.isObject() && JS::IsCallable(&value.toObject()))
        {
            JS::RootedObject obj(cx, &value.toObject());

            JS::RootedValue funcVal(cx, value);
            JS::RootedValue rval(cx);

            JS::HandleValueArray emptyArgs = JS::HandleValueArray::empty();
            if (CallFunction(cx, obj, emptyArgs, &rval) == false)
            {
                return false;
            }
            out.set(rval);
            return true;
        }

        // Otherwise just assign the value to out
        out.set(value);
        return true;
    }

    JSObject* JSHelper2::CreateArray(JSContext* cx, const vector<i32>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (u32 i = 0; i < data.size(); ++i)
        {
            JS::RootedValue v(cx);
            v.setInt32(data[i]);
            JS_SetElement(cx, arr, i, v);
        }

        return arr;
    }

    JSObject* JSHelper2::CreateArray(JSContext* cx, const vector<u32>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (u32 i = 0; i < data.size(); ++i)
        {
            JS::RootedValue v(cx);
            v.setNumber(data[i]);
            JS_SetElement(cx, arr, i, v);
        }

        return arr;
    }

    JSObject* JSHelper2::CreateArray(JSContext* cx, const vector<f32>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (u32 i = 0; i < data.size(); ++i)
        {
            JS::RootedValue v(cx);
            v.setNumber(data[i]);
            JS_SetElement(cx, arr, i, v);
        }

        return arr;
    }

    JSObject* JSHelper2::CreateArray(JSContext* cx, const vector<f64>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (u32 i = 0; i < data.size(); ++i)
        {
            JS::RootedValue v(cx);
            v.setNumber(data[i]);
            JS_SetElement(cx, arr, i, v);
        }

        return arr;
    }

    JSObject* JSHelper2::CreateArray(JSContext* cx, const vector<JS::HandleObject>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (u32 i = 0; i < data.size(); ++i)
        {
            JS::RootedValue v(cx);
            v.set(JS::ObjectValue(*data[i]));
            JS_SetElement(cx, arr, i, v);
        }

        return arr;
    }

    JSObject* JSHelper2::CreateArrayBuffer(JSContext* cx, std::span<u8> data)
    {
        void* buf = JS_malloc(cx, data.size_bytes());
        if (!buf)
            return nullptr;
        memcpy(buf, data.data(), data.size_bytes());
        JS::RootedObject arrayBuffer(
            cx, JS::NewArrayBufferWithContents(cx, data.size_bytes(), buf,
                                               JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory));

        if (!arrayBuffer)
        {
            JS_free(cx, buf);
            return nullptr;
        }

        return arrayBuffer;
    }

    JSString* JSHelper2::CreateString(JSContext* cx, const std::string_view& str)
    {
        return JS_NewStringCopyUTF8Z(cx, JS::ConstUTF8CharsZ(str.data(), str.length()));
    }

    JSString* JSHelper2::CreateString(JSContext* cx, const aiString str)
    {
        return JS_NewStringCopyUTF8Z(cx, JS::ConstUTF8CharsZ(str.data, str.length));
    }

    JSObject* JSHelper2::CreateStringArray(JSContext* cx, const vector<string>& data)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, data.size()));

        for (size_t i = 0; i < data.size(); ++i)
        {
            JS::RootedString s(cx, CreateString(cx, data[i]));
            JS::RootedValue v(cx);
            v.setString(s);
            JS_SetElement(cx, arr, static_cast<uint32_t>(i), v);
        }

        return arr;
    }

    bool JSHelper2::ReadWrapperObject(JSContext* cx, JS::HandleValue val, JS::HandleObject proto,
                                      JS::MutableHandleObject out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        if (!InstanceOf(cx, obj, proto)) return false;

        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadArgWrapperObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::HandleObject proto, JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadWrapperObject(cx, argv[idx], proto, out);
    }

    bool JSHelper2::ReadPropWrapperObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject proto,
                                          JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadWrapperObject(cx, v, proto, out);
    }

    bool JSHelper2::ReadArrayElementWrapperObject(JSContext* cx, JS::HandleObject arr, size_t index,
                                                  JS::HandleObject proto, JS::MutableHandleObject out)
    {
        u32 len;
        JS::GetArrayLength(cx, arr, &len);
        if (index >= len) return false;
        JS::RootedValue v(cx);
        if (!JS_GetElement(cx, arr, index, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadWrapperObject(cx, v, proto, out);
    }

    bool JSHelper2::ReadArgOptionalWrapperObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                                 JS::HandleObject proto, JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadWrapperObject(cx, argv[idx], proto, out);
    }

    bool JSHelper2::ReadPropOptionalWrapperObject(JSContext* cx, JS::HandleObject obj, const char* name,
                                                  JS::HandleObject proto, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadWrapperObject(cx, v, proto, out);
    }

    bool JSHelper2::ReadObject(JSContext* cx, JS::HandleValue val,
                               JS::MutableHandleObject out)
    {
        if (!val.isObject()) return false;
        JS::RootedObject obj(cx, &val.toObject());
        out.set(obj);
        return true;
    }

    bool JSHelper2::ReadArgObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                  JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return false;
        return ReadObject(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropObject(JSContext* cx, JS::HandleObject obj, const char* name,
                                   JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadObject(cx, v, out);
    }

    bool JSHelper2::ReadArrayElementObject(JSContext* cx, JS::HandleObject arr, size_t index,
                                           JS::MutableHandleObject out)
    {
        u32 len;
        JS::GetArrayLength(cx, arr, &len);
        if (index >= len) return false;
        JS::RootedValue v(cx);
        if (!JS_GetElement(cx, arr, index, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadObject(cx, v, out);
    }

    bool JSHelper2::ReadArgOptionalObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                          JS::MutableHandleObject out)
    {
        if (idx >= argv.length()) return true;
        if (argv[idx].isUndefined()) return true;
        return ReadObject(cx, argv[idx], out);
    }

    bool JSHelper2::ReadPropOptionalObject(JSContext* cx, JS::HandleObject obj, const char* name,
                                           JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!JS_GetProperty(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return true;
        return ReadObject(cx, v, out);
    }

    bool JSHelper2::InstanceOf(JSContext* cx, JS::HandleObject obj, JS::HandleObject cls)
    {
        if (!obj) return false;

        JS::RootedValue ctorVal(cx);
        if (!JS_GetProperty(cx, cls, "constructor", &ctorVal))
        {
            return false;
        }
        JS::RootedObject ctorObj(cx, &ctorVal.toObject());
        JS::RootedValue objVal(cx, JS::ObjectValue(*obj));
        bool result = false;
        JS_HasInstance(cx, ctorObj, objVal, &result);

        return result;
    }

    bool JSHelper2::ReadArrayBufferOrView(JSContext* cx, JS::HandleValue value, std::span<u8>& outBytes)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadArrayBufferOrView(cx, obj, outBytes);
    }

    bool JSHelper2::ReadArrayBufferOrView(JSContext* cx, JS::HandleObject obj, std::span<u8>& outBytes)
    {
        // Accept ArrayBuffer, SharedArrayBuffer, or any ArrayBufferView (TypedArray/DataView)
        // We use JS public API to access raw bytes. Caller must ensure lifetime while using span.
        if (JS::IsArrayBufferObject(obj) || JS::IsSharedArrayBufferObject(obj))
        {
            JS::AutoCheckCannotGC nogc;
            bool isShared = JS::IsSharedArrayBufferObject(obj);
            size_t byteLen = JS::IsSharedArrayBufferObject(obj)
                                 ? JS::GetSharedArrayBufferByteLength(obj)
                                 : JS::GetArrayBufferByteLength(obj);
            u8* ptr = JS::IsSharedArrayBufferObject(obj)
                          ? JS::GetSharedArrayBufferData(obj, &isShared, nogc)
                          : JS::GetArrayBufferData(obj, &isShared, nogc);
            if (!ptr) return false;
            outBytes = std::span<u8>(reinterpret_cast<u8*>(ptr), byteLen);
            return true;
        }

        if (JS_IsArrayBufferViewObject(obj))
        {
            JS::AutoCheckCannotGC nogc;
            bool isShared = false;
            size_t byteLen = JS_GetArrayBufferViewByteLength(obj);
            u8* ptr = static_cast<u8*>(JS_GetArrayBufferViewData(obj, &isShared, nogc));
            if (!ptr) return false;
            outBytes = std::span<u8>(reinterpret_cast<u8*>(ptr), byteLen);
            return true;
        }

        return false;
    }
}
