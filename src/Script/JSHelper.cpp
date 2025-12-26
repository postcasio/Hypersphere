#include "JSHelper.h"
#include <js/Array.h>
#include <js/ArrayBuffer.h>
#include <js/SharedArrayBuffer.h>
#include <js/experimental/TypedData.h>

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
    bool JSHelper::ToCString(JSContext* cx, JS::HandleString str, std::string& out)
    {
        size_t len = JS::GetStringLength(str);
        out.resize(len);
        JS::UniqueChars utf8 = JS_EncodeStringToUTF8(cx, str);
        if (!utf8) return false;
        out.assign(utf8.get());
        return true;
    }

    bool JSHelper::HasProperty(JSContext* cx, JS::HandleObject obj, const char* name, bool& outHas)
    {
        bool found = false;
        if (!JS_HasProperty(cx, obj, name, &found)) return false;
        outHas = found;
        return true;
    }

    bool JSHelper::GetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleValue out)
    {
        return JS_GetProperty(cx, obj, name, out);
    }

    bool JSHelper::SetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleValue value)
    {
        return JS_SetProperty(cx, obj, name, value);
    }

    bool JSHelper::GetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        out = JS::ToBoolean(v);
        return true;
    }

    bool JSHelper::GetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return JS::ToInt32(cx, v, &out);
    }

    bool JSHelper::GetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return JS::ToUint32(cx, v, &out);
    }

    bool JSHelper::GetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return JS::ToNumber(cx, v, &out);
    }

    bool JSHelper::GetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string& out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        JS::RootedString s(cx, JS::ToString(cx, v));
        if (!s) return false;
        return JSHelper::ToCString(cx, s, out);
    }

    // New composite getters for vecN types
    bool JSHelper::GetPropertyVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out)
    {
        // First try array form for backward compatibility
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 2) return false;
            JS::RootedValue v(cx);
            f64 tmp[2];
            for (u32 i = 0; i < 2; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToNumber(cx, v, &tmp[i])) return false;
            }
            out = vec2{static_cast<f32>(tmp[0]), static_cast<f32>(tmp[1])};
            return true;
        }
        // Fallback: property might be a Vec2 Script API instance
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined() || !v.isObject()) return false;
        JS::RootedObject o(cx, &v.toObject());
        if (!JS_InstanceOf(cx, o, &Api::Vec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::Vec2::FromObject(o);
        if (!wrapper || !wrapper->GetData()) return false;
        out = wrapper->GetData()->Value;
        return true;
    }

    bool JSHelper::GetPropertyVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 3) return false;
            JS::RootedValue v(cx);
            f64 tmp[3];
            for (u32 i = 0; i < 3; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToNumber(cx, v, &tmp[i])) return false;
            }
            out = vec3{static_cast<f32>(tmp[0]), static_cast<f32>(tmp[1]), static_cast<f32>(tmp[2])};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined() || !v.isObject()) return false;
        JS::RootedObject o(cx, &v.toObject());
        if (!JS_InstanceOf(cx, o, &Api::Vec3::Clasp, nullptr)) return false;
        auto* w = Api::Vec3::FromObject(o);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::GetPropertyVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 4) return false;
            JS::RootedValue v(cx);
            f64 tmp[4];
            for (u32 i = 0; i < 4; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToNumber(cx, v, &tmp[i])) return false;
            }
            out = vec4{static_cast<f32>(tmp[0]), static_cast<f32>(tmp[1]), static_cast<f32>(tmp[2]), static_cast<f32>(tmp[3])};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined() || !v.isObject()) return false;
        JS::RootedObject o(cx, &v.toObject());
        if (!JS_InstanceOf(cx, o, &Api::Vec4::Clasp, nullptr)) return false;
        auto* w = Api::Vec4::FromObject(o);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::GetPropertyIVec2(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec2& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 2) return false;
            JS::RootedValue v(cx);
            i32 tmp[2];
            for (u32 i = 0; i < 2; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToInt32(cx, v, &tmp[i])) return false;
            }
            out = HS::ivec2{tmp[0], tmp[1]};
            return true;
        }
        // Fallback: try Vec2 Script API instance and cast
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec2(cx, v, out);
    }

    bool JSHelper::GetPropertyIVec3(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec3& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 3) return false;
            JS::RootedValue v(cx);
            i32 tmp[3];
            for (u32 i = 0; i < 3; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToInt32(cx, v, &tmp[i])) return false;
            }
            out = HS::ivec3{tmp[0], tmp[1], tmp[2]};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec3(cx, v, out);
    }

    bool JSHelper::GetPropertyIVec4(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec4& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 4) return false;
            JS::RootedValue v(cx);
            i32 tmp[4];
            for (u32 i = 0; i < 4; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToInt32(cx, v, &tmp[i])) return false;
            }
            out = HS::ivec4{tmp[0], tmp[1], tmp[2], tmp[3]};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadIVec4(cx, v, out);
    }

    bool JSHelper::GetPropertyUVec2(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec2& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 2) return false;
            JS::RootedValue v(cx);
            u32 tmp[2];
            for (u32 i = 0; i < 2; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToUint32(cx, v, &tmp[i])) return false;
            }
            out = HS::uvec2{tmp[0], tmp[1]};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec2(cx, v, out);
    }

    bool JSHelper::GetPropertyUVec3(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec3& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 3) return false;
            JS::RootedValue v(cx);
            u32 tmp[3];
            for (u32 i = 0; i < 3; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToUint32(cx, v, &tmp[i])) return false;
            }
            out = HS::uvec3{tmp[0], tmp[1], tmp[2]};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec3(cx, v, out);
    }

    bool JSHelper::GetPropertyUVec4(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec4& out)
    {
        JS::RootedObject arr(cx);
        if (GetPropertyArray(cx, obj, name, &arr))
        {
            u32 len = 0;
            if (!GetArrayLength(cx, arr, len) || len != 4) return false;
            JS::RootedValue v(cx);
            u32 tmp[4];
            for (u32 i = 0; i < 4; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &v)) return false;
                if (v.isUndefined()) return false;
                if (!JS::ToUint32(cx, v, &tmp[i])) return false;
            }
            out = HS::uvec4{tmp[0], tmp[1], tmp[2], tmp[3]};
            return true;
        }
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined()) return false;
        return ReadUVec4(cx, v, out);
    }

    bool JSHelper::SetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool value)
    {
        JS::RootedValue v(cx, JS::BooleanValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32 value)
    {
        JS::RootedValue v(cx, JS::Int32Value(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64 value)
    {
        JS::RootedValue v(cx, JS::NumberValue(value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string_view value)
    {
        JS::RootedString s(cx, JS_NewStringCopyN(cx, value.data(), value.size()));
        if (!s) return false;
        JS::RootedValue v(cx, JS::StringValue(s));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::GetPropertyObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out)
    {
        JS::RootedValue v(cx);
        if (!GetPropertyValue(cx, obj, name, &v)) return false;
        if (v.isUndefined() || !v.isObject()) return false;
        out.set(&v.toObject());
        return true;
    }

    bool JSHelper::GetPropertyArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                    JS::MutableHandleObject outArray)
    {
        JS::RootedObject arr(cx);
        if (!GetPropertyObject(cx, obj, name, &arr)) return false;
        bool isArray = false;
        if (!JS::IsArrayObject(cx, arr, &isArray)) return false;
        if (!isArray) return false;
        outArray.set(arr);
        return true;
    }

    bool JSHelper::GetArrayLength(JSContext* cx, JS::HandleObject arrayObj, u32& outLen)
    {
        return JS::GetArrayLength(cx, arrayObj, &outLen);
    }

    bool JSHelper::GetArrayElementValue(JSContext* cx, JS::HandleObject arrayObj, u32 index,
                                        JS::MutableHandleValue out)
    {
        return JS_GetElement(cx, arrayObj, index, out);
    }

    bool JSHelper::SetPropertyObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject value)
    {
        JS::RootedValue v(cx, JS::ObjectValue(*value));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetPropertyArray(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject arrayValue)
    {
        bool isArray = false;
        if (!JS::IsArrayObject(cx, arrayValue, &isArray) || !isArray) return false;
        JS::RootedValue v(cx, JS::ObjectValue(*arrayValue));
        return SetPropertyValue(cx, obj, name, v);
    }

    bool JSHelper::SetArrayElementValue(JSContext* cx, JS::HandleObject arrayObj, u32 index, JS::HandleValue value)
    {
        bool isArray = false;
        if (!JS::IsArrayObject(cx, arrayObj, &isArray) || !isArray) return false;
        return JS_SetElement(cx, arrayObj, index, value);
    }

    bool JSHelper::ReadStringArray(JSContext* cx, JS::HandleObject arrayObj, std::vector<std::string>& out)
    {
        u32 len = 0;
        if (!GetArrayLength(cx, arrayObj, len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, arrayObj, i, &v)) return false;
            if (v.isUndefined()) return false;
            JS::RootedString s(cx, JS::ToString(cx, v));
            if (!s) return false;
            std::string item;
            if (!JSHelper::ToCString(cx, s, item)) return false;
            out.emplace_back(std::move(item));
        }
        return true;
    }

    bool JSHelper::ReadDoubleArray(JSContext* cx, JS::HandleObject arrayObj, std::vector<f64>& out)
    {
        u32 len = 0;
        if (!GetArrayLength(cx, arrayObj, len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, arrayObj, i, &v)) return false;
            if (v.isUndefined()) return false;
            f64 num;
            if (!JS::ToNumber(cx, v, &num)) return false;
            out.emplace_back(num);
        }
        return true;
    }

    bool JSHelper::ReadUint32Array(JSContext* cx, JS::HandleObject arrayObj, std::vector<u32>& out)
    {
        u32 len = 0;
        if (!GetArrayLength(cx, arrayObj, len)) return false;
        out.clear();
        out.reserve(len);
        JS::RootedValue v(cx);
        for (u32 i = 0; i < len; ++i)
        {
            if (!JS_GetElement(cx, arrayObj, i, &v)) return false;
            if (v.isUndefined()) return false;
            u32 num;
            if (!JS::ToUint32(cx, v, &num)) return false;
            out.emplace_back(num);
        }
        return true;
    }

    // Convenience readers for Vec2 Script API objects only
    bool JSHelper::ReadVec2(JSContext* cx, JS::HandleObject obj, vec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::Vec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        out = wrapper->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadIVec2(JSContext* cx, JS::HandleObject obj, HS::ivec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::IVec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        const auto v = wrapper->GetData()->Value;
        out = HS::ivec2{static_cast<i32>(v.x), static_cast<i32>(v.y)};
        return true;
    }

    bool JSHelper::ReadUVec2(JSContext* cx, JS::HandleObject obj, HS::uvec2& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec2::Clasp, nullptr)) return false;
        auto* wrapper = Api::UVec2::FromObject(obj);
        if (!wrapper || !wrapper->GetData()) return false;
        const auto v = wrapper->GetData()->Value;
        out = HS::uvec2{static_cast<u32>(v.x), static_cast<u32>(v.y)};
        return true;
    }

    bool JSHelper::ReadVec2(JSContext* cx, JS::HandleValue value, vec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec2(cx, obj, out);
    }

    bool JSHelper::ReadIVec2(JSContext* cx, JS::HandleValue value, HS::ivec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec2(cx, obj, out);
    }

    bool JSHelper::ReadUVec2(JSContext* cx, JS::HandleValue value, HS::uvec2& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec2(cx, obj, out);
    }

    // New readers for Vec3 Script API objects only
    bool JSHelper::ReadVec3(JSContext* cx, JS::HandleObject obj, vec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec3::Clasp, nullptr)) return false;
        auto* w = Api::Vec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadIVec3(JSContext* cx, JS::HandleObject obj, HS::ivec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec3::Clasp, nullptr)) return false;
        auto* w = Api::IVec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = HS::ivec3{(i32)v.x, (i32)v.y, (i32)v.z};
        return true;
    }

    bool JSHelper::ReadUVec3(JSContext* cx, JS::HandleObject obj, HS::uvec3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec3::Clasp, nullptr)) return false;
        auto* w = Api::UVec3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = HS::uvec3{(u32)v.x, (u32)v.y, (u32)v.z};
        return true;
    }

    bool JSHelper::ReadVec3(JSContext* cx, JS::HandleValue value, vec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec3(cx, obj, out);
    }

    bool JSHelper::ReadIVec3(JSContext* cx, JS::HandleValue value, HS::ivec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec3(cx, obj, out);
    }

    bool JSHelper::ReadUVec3(JSContext* cx, JS::HandleValue value, HS::uvec3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec3(cx, obj, out);
    }

    // New readers for Vec4 Script API objects only
    bool JSHelper::ReadVec4(JSContext* cx, JS::HandleObject obj, vec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Vec4::Clasp, nullptr)) return false;
        auto* w = Api::Vec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadIVec4(JSContext* cx, JS::HandleObject obj, HS::ivec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::IVec4::Clasp, nullptr)) return false;
        auto* w = Api::IVec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = HS::ivec4{(i32)v.x, (i32)v.y, (i32)v.z, (i32)v.w};
        return true;
    }

    bool JSHelper::ReadUVec4(JSContext* cx, JS::HandleObject obj, HS::uvec4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::UVec4::Clasp, nullptr)) return false;
        auto* w = Api::UVec4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        const auto v = w->GetData()->Value;
        out = HS::uvec4{(u32)v.x, (u32)v.y, (u32)v.z, (u32)v.w};
        return true;
    }

    bool JSHelper::ReadVec4(JSContext* cx, JS::HandleValue value, vec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadVec4(cx, obj, out);
    }

    bool JSHelper::ReadIVec4(JSContext* cx, JS::HandleValue value, HS::ivec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadIVec4(cx, obj, out);
    }

    bool JSHelper::ReadUVec4(JSContext* cx, JS::HandleValue value, HS::uvec4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadUVec4(cx, obj, out);
    }

    // Read Mat/Quat values from Script Api instances only
    bool JSHelper::ReadMat3(JSContext* cx, JS::HandleObject obj, mat3& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Mat3::Clasp, nullptr)) return false;
        auto* w = Api::Mat3::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadMat4(JSContext* cx, JS::HandleObject obj, mat4& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Mat4::Clasp, nullptr)) return false;
        auto* w = Api::Mat4::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadQuat(JSContext* cx, JS::HandleObject obj, quat& out)
    {
        if (!JS_InstanceOf(cx, obj, &Api::Quat::Clasp, nullptr)) return false;
        auto* w = Api::Quat::FromObject(obj);
        if (!w || !w->GetData()) return false;
        out = w->GetData()->Value;
        return true;
    }

    bool JSHelper::ReadMat3(JSContext* cx, JS::HandleValue value, mat3& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadMat3(cx, obj, out);
    }

    bool JSHelper::ReadMat4(JSContext* cx, JS::HandleValue value, mat4& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadMat4(cx, obj, out);
    }

    bool JSHelper::ReadQuat(JSContext* cx, JS::HandleValue value, quat& out)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return ReadQuat(cx, obj, out);
    }

    // CreateArray overloads
    JSObject* JSHelper::CreateArray(JSContext* cx, const vec3& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 3));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        val.setNumber(static_cast<f64>(v.x));
        JS_SetElement(cx, arr, 0, val);
        val.setNumber(static_cast<f64>(v.y));
        JS_SetElement(cx, arr, 1, val);
        val.setNumber(static_cast<f64>(v.z));
        JS_SetElement(cx, arr, 2, val);
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const ivec3& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 3));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        val.setInt32(v.x);
        JS_SetElement(cx, arr, 0, val);
        val.setInt32(v.y);
        JS_SetElement(cx, arr, 1, val);
        val.setInt32(v.z);
        JS_SetElement(cx, arr, 2, val);
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const uvec3& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 3));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        val.setNumber(static_cast<u32>(v.x));
        JS_SetElement(cx, arr, 0, val);
        val.setNumber(static_cast<u32>(v.y));
        JS_SetElement(cx, arr, 1, val);
        val.setNumber(static_cast<u32>(v.z));
        JS_SetElement(cx, arr, 2, val);
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const vector<u32>& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, v.size()));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        for (u32 i = 0; i < v.size(); ++i)
        {
            val.setNumber(v[i]);
            JS_SetElement(cx, arr, i, val);
        }
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const vector<i32>& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, v.size()));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        for (u32 i = 0; i < v.size(); ++i)
        {
            val.setInt32(v[i]);
            JS_SetElement(cx, arr, i, val);
        }
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const vector<f32>& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, v.size()));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        for (u32 i = 0; i < v.size(); ++i)
        {
            val.setNumber(v[i]);
            JS_SetElement(cx, arr, i, val);
        }
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const vector<f64>& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, v.size()));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        for (u32 i = 0; i < v.size(); ++i)
        {
            val.setNumber(v[i]);
            JS_SetElement(cx, arr, i, val);
        }
        return arr;
    }

    JSObject* JSHelper::CreateArray(JSContext* cx, const vector<string>& v)
    {
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, v.size()));
        if (!arr) return nullptr;
        JS::RootedValue val(cx);
        for (u32 i = 0; i < v.size(); ++i)
        {
            JS::RootedString s(cx, JS_NewStringCopyN(cx, v[i].c_str(), v[i].size()));
            if (!s) return nullptr;
            val.setString(s);
            JS_SetElement(cx, arr, i, val);
        }
        return arr;
    }

    bool JSHelper::GetArrayBufferOrViewSpan(JSContext* cx, JS::HandleValue value, std::span<u8>& outBytes)
    {
        if (!value.isObject()) return false;
        JS::RootedObject obj(cx, &value.toObject());
        return GetArrayBufferOrViewSpan(cx, obj, outBytes);
    }

    bool JSHelper::GetArrayBufferOrViewSpan(JSContext* cx, JS::HandleObject obj, std::span<u8>& outBytes)
    {
        // Accept ArrayBuffer, SharedArrayBuffer, or any ArrayBufferView (TypedArray/DataView)
        // We use JS public API to access raw bytes. Caller must ensure lifetime while using span.
        // ArrayBuffer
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

        // TypedArray/DataView (ArrayBufferView)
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

    bool JSHelper::CallFunction(JSContext* cx, JS::HandleObject funcObj,
                              const JS::HandleValueArray& argv, JS::MutableHandleValue rval)
    {
        if (!JS::IsCallable(funcObj))
        {
            // Not callable
            rval.setUndefined();
            return true;
        }

        JS::RootedValue func(cx, JS::ObjectValue(*funcObj));
        if (!JS::Call(cx, JS::UndefinedHandleValue, func, argv, rval))
        {
            return false;
        }

        return true;
    }

    bool JSHelper::CallSuperMethod(JSContext* cx,
               JS::HandleObject thisObj,
               JS::HandleObject protoObj,
               const char* name,
               JS::HandleValueArray args,
               JS::MutableHandleValue rval)
    {
        JS::RootedValue funVal(cx);
        if (!JS_GetProperty(cx, protoObj, name, &funVal))
            return false;

        if (!funVal.isObject() || !JS::IsCallable(&funVal.toObject())) {
            JS_ReportErrorUTF8(cx, "Super method '%s' not callable", name);
            return false;
        }

        return JS_CallFunctionValue(cx, thisObj, funVal, args, rval);
    }

    // Call a named method on an object if it exists and is callable. If the property doesn't exist
    // or isn't a function, this is a no-op and returns true. Returns false if a JS error occurs.
    bool JSHelper::CallMethod(JSContext* cx, JS::HandleObject obj, const char* name,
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
            return false;
        }

        return true;
    }

}
