#pragma once

#include "JSEngine.h"
#include <string>
#include <string_view>
#include <vector>
#include <span>
#include <assimp/types.h>

#include "../HS.h"

namespace HS::Script
{
    struct JSHelper2
    {
        static bool ReadInt32(JSContext* cx, JS::HandleValue val, i32& out);
        static bool ReadUint32(JSContext* cx, JS::HandleValue val, u32& out);
        static bool ReadInt64(JSContext* cx, JS::HandleValue val, i64& out);
        static bool ReadUint64(JSContext* cx, JS::HandleValue val, u64& out);
        static bool ReadFloat(JSContext* cx, JS::HandleValue val, f32& out);
        static bool ReadDouble(JSContext* cx, JS::HandleValue val, f64& out);
        static bool ReadBool(JSContext* cx, JS::HandleValue val, bool& out);
        static bool ReadString(JSContext* cx, JS::HandleValue val, string& out);
        static bool ReadArray(JSContext* cx, JS::HandleValue val, JS::MutableHandleObject out);
        static bool ReadArray(JSContext* cx, JS::HandleValue val, JS::Heap<JSObject*>& out);
        static bool ReadArrayBufferOrView(JSContext* cx, JS::HandleValue value, std::span<u8>& outBytes);
        static bool ReadArrayBufferOrView(JSContext* cx, JS::HandleObject obj, std::span<u8>& outBytes);
        static bool ReadStringArray(JSContext* cx, JS::HandleValue val, vector<string>& out);
        static bool ReadFloatArray(JSContext* cx, JS::HandleValue val, vector<f32>& out);
        static bool ReadDoubleArray(JSContext* cx, JS::HandleValue val, vector<f64>& out);
        static bool ReadUint32Array(JSContext* cx, JS::HandleValue val, vector<u32>& out);
        static bool ReadVec2(JSContext* cx, JS::HandleObject obj, vec2& out);
        static bool ReadIVec2(JSContext* cx, JS::HandleObject obj, ivec2& out);
        static bool ReadUVec2(JSContext* cx, JS::HandleObject obj, uvec2& out);
        static bool ReadVec2(JSContext* cx, JS::HandleValue value, vec2& out);
        static bool ReadIVec2(JSContext* cx, JS::HandleValue value, ivec2& out);
        static bool ReadUVec2(JSContext* cx, JS::HandleValue value, uvec2& out);
        static bool ReadVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadIVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadIVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadUVec2(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadUVec2(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadVec3(JSContext* cx, JS::HandleObject obj, vec3& out);
        static bool ReadIVec3(JSContext* cx, JS::HandleObject obj, ivec3& out);
        static bool ReadUVec3(JSContext* cx, JS::HandleObject obj, uvec3& out);
        static bool ReadVec3(JSContext* cx, JS::HandleValue value, vec3& out);
        static bool ReadIVec3(JSContext* cx, JS::HandleValue value, ivec3& out);
        static bool ReadUVec3(JSContext* cx, JS::HandleValue value, uvec3& out);
        static bool ReadVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadIVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadIVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadUVec3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadUVec3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadVec4(JSContext* cx, JS::HandleObject obj, vec4& out);
        static bool ReadIVec4(JSContext* cx, JS::HandleObject obj, ivec4& out);
        static bool ReadUVec4(JSContext* cx, JS::HandleObject obj, uvec4& out);
        static bool ReadVec4(JSContext* cx, JS::HandleValue value, vec4& out);
        static bool ReadIVec4(JSContext* cx, JS::HandleValue value, ivec4& out);
        static bool ReadUVec4(JSContext* cx, JS::HandleValue value, uvec4& out);
        static bool ReadVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadIVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadIVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadUVec4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadUVec4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadMat3(JSContext* cx, JS::HandleObject obj, mat3& out);
        static bool ReadMat4(JSContext* cx, JS::HandleObject obj, mat4& out);
        static bool ReadQuat(JSContext* cx, JS::HandleObject obj, quat& out);
        static bool ReadMat3(JSContext* cx, JS::HandleValue value, mat3& out);
        static bool ReadMat4(JSContext* cx, JS::HandleValue value, mat4& out);
        static bool ReadQuat(JSContext* cx, JS::HandleValue value, quat& out);
        static bool ReadMat3(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadMat3(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadMat4(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadMat4(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadQuat(JSContext* cx, JS::HandleValue value, JS::MutableHandleObject out);
        static bool ReadQuat(JSContext* cx, JS::HandleValue value, JS::Heap<JSObject*>& out);
        static bool ReadFunction(JSContext* cx, JS::HandleValue val, JS::MutableHandleObject out);
        static bool ReadFunction(JSContext* cx, JS::HandleValue val, JS::Heap<JSObject*>& out);

        static bool ReadArgInt32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i32& out);
        static bool ReadArgUint32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u32& out);
        static bool ReadArgInt64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i64& out);
        static bool ReadArgUint64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u64& out);
        static bool ReadArgFloat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f32& out);
        static bool ReadArgDouble(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f64& out);
        static bool ReadArgBool(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, bool& out);
        static bool ReadArgFloatArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                       vector<f32>& out);
        static bool ReadArgDoubleArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                       vector<f64>& out);
        static bool ReadArgString(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, string& out);
        static bool ReadArgStringArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                       vector<string>& out);
        static bool ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec2& out);
        static bool ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec3& out);
        static bool ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec4& out);
        static bool ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec2& out);
        static bool ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec3& out);
        static bool ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec4& out);
        static bool ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec2& out);
        static bool ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec3& out);
        static bool ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec4& out);
        static bool ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat3& out);
        static bool ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat4& out);
        static bool ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, quat& out);
        static bool ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                JS::MutableHandleObject out);
        static bool ReadArgQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);
        static bool ReadArgFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                    JS::Heap<JSObject*>& out);
        static bool ReadArgArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                 JS::MutableHandleObject out);
        static bool ReadArgArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::Heap<JSObject*>& out);

        static bool ReadArgOptionalInt32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i32& out);
        static bool ReadArgOptionalUint32(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u32& out);
        static bool ReadArgOptionalInt64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, i64& out);
        static bool ReadArgOptionalUint64(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, u64& out);
        static bool ReadArgOptionalFloat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f32& out);
        static bool ReadArgOptionalDouble(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, f64& out);
        static bool ReadArgOptionalBool(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, bool& out);
        static bool ReadArgOptionalArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalString(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                          string& out);
        static bool ReadArgOptionalStringArray(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                               vector<string>& out);
        static bool ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec2& out);
        static bool ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec3& out);
        static bool ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, vec4& out);
        static bool ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec2& out);
        static bool ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec3& out);
        static bool ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, ivec4& out);
        static bool ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec2& out);
        static bool ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec3& out);
        static bool ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, uvec4& out);
        static bool ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::MutableHandleObject out);
        static bool ReadArgOptionalVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalIVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalIVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalIVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalUVec2(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalUVec3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalUVec4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                         JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat3& out);
        static bool ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, mat4& out);
        static bool ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, quat& out);
        static bool ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalMat3(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalMat4(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::MutableHandleObject out);
        static bool ReadArgOptionalQuat(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                        JS::Heap<JSObject*>& out);
        static bool ReadArgOptionalFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                            JS::Heap<JSObject*>& out);
        static bool ReadSetterArgOptionalFunction(JSContext* cx, const JS::HandleValueArray& argv, size_t idx,
                                                  JS::Heap<JSObject*>& out);

        static bool ReadPropInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out);
        static bool ReadPropUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out);
        static bool ReadPropInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64& out);
        static bool ReadPropUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64& out);
        static bool ReadPropFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32& out);
        static bool ReadPropDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out);
        static bool ReadPropBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out);
        static bool ReadPropFloatArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                        vector<f32>& out);
        static bool ReadPropDoubleArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                        vector<f64>& out);
        static bool ReadPropArrayBufferOrView(JSContext* cx, JS::HandleObject obj, const char* name, std::span<u8>& out);
        static bool ReadPropString(JSContext* cx, JS::HandleObject obj, const char* name, string& out);
        static bool ReadPropStringArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                        vector<string>& out);
        static bool ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out);
        static bool ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out);
        static bool ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out);
        static bool ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, ivec2& out);
        static bool ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, ivec3& out);
        static bool ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, ivec4& out);
        static bool ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, uvec2& out);
        static bool ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, uvec3& out);
        static bool ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, uvec4& out);
        static bool ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropIVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropIVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropIVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropUVec2(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropUVec3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropUVec4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, mat3& out);
        static bool ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, mat4& out);
        static bool ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, quat& out);
        static bool ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropMat3(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropMat4(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropQuat(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropFunction(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);
        static bool ReadPropArray(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadPropArray(JSContext* cx, JS::HandleObject obj, const char* name, JS::Heap<JSObject*>& out);

        static bool ReadPropOptionalInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out);
        static bool ReadPropOptionalUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out);
        static bool ReadPropOptionalInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64& out);
        static bool ReadPropOptionalUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64& out);
        static bool ReadPropOptionalFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32& out);
        static bool ReadPropOptionalDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out);
        static bool ReadPropOptionalBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out);
        static bool ReadPropOptionalString(JSContext* cx, JS::HandleObject obj, const char* name, string& out);
        static bool ReadPropOptionalArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalStringArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                                vector<string>& out);
        static bool ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out);
        static bool ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out);
        static bool ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out);
        static bool ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name, ivec2& out);
        static bool ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name, ivec3& out);
        static bool ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name, ivec4& out);
        static bool ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name, uvec2& out);
        static bool ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name, uvec3& out);
        static bool ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name, uvec4& out);
        static bool ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::MutableHandleObject out);
        static bool ReadPropOptionalVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalIVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalIVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalIVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalUVec2(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalUVec3(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalUVec4(JSContext* cx, JS::HandleObject obj, const char* name,
                                          JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name, mat3& out);
        static bool ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name, mat4& out);
        static bool ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name, quat& out);
        static bool ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalMat3(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalMat4(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::MutableHandleObject out);
        static bool ReadPropOptionalQuat(JSContext* cx, JS::HandleObject obj, const char* name,
                                         JS::Heap<JSObject*>& out);
        static bool ReadPropOptionalFunction(JSContext* cx, JS::HandleObject obj, const char* name,
                                             JS::Heap<JSObject*>& out);

        static bool SetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleValue value);
        static bool SetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool value);
        static bool SetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32 value);
        static bool SetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32 value);
        static bool SetPropertyInt64(JSContext* cx, JS::HandleObject obj, const char* name, i64 value);
        static bool SetPropertyUint64(JSContext* cx, JS::HandleObject obj, const char* name, u64 value);
        static bool SetPropertyFloat(JSContext* cx, JS::HandleObject obj, const char* name, f32 value);
        static bool SetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64 value);
        static bool SetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string_view value);

        static bool InstanceOf(JSContext* cx, JS::HandleObject obj, JS::HandleObject cls);

        static bool CallFunction(JSContext* cx, JS::HandleObject funcObj, const JS::HandleValueArray& argv,
                                 JS::MutableHandleValue rval);
        static bool CallFunction(JSContext* cx, JS::Heap<JSObject*>& funcObj, const JS::HandleValueArray& argv,
                                 JS::MutableHandleValue rval);
        static bool CallSuperMethod(JSContext* cx, JS::HandleObject thisObj, JS::HandleObject protoObj,
                                    const char* name, JS::HandleValueArray args, JS::MutableHandleValue rval);
        static bool CallMethod(JSContext* cx, JS::HandleObject obj, const char* name, const JS::HandleValueArray& argv,
                               JS::MutableHandleValue rval);

        static JSObject* CreateArray(JSContext* cx, const vector<i32>& data);
        static JSObject* CreateArray(JSContext* cx, const vector<u32>& data);
        static JSObject* CreateArray(JSContext* cx, const vector<f32>& data);
        static JSObject* CreateArray(JSContext* cx, const vector<f64>& data);
        static JSObject* CreateArray(JSContext* cx, const vector<JS::HandleObject>& data);
        static JSObject* CreateArrayBuffer(JSContext* cx, std::span<u8> data);

        static JSString* CreateString(JSContext* cx, const string_view& str);
        JSString* CreateString(JSContext* cx, aiString str);
        static JSObject* CreateStringArray(JSContext* cx, const vector<string>& data);

        static bool ReadWrapperObject(JSContext* cx, JS::HandleValue val, JS::HandleObject proto, JS::MutableHandleObject out);
        static bool ReadArgWrapperObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::HandleObject proto, JS::MutableHandleObject out);
        static bool ReadPropWrapperObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject proto, JS::MutableHandleObject out);
        static bool ReadArrayElementWrapperObject(JSContext* cx, JS::HandleObject arr, size_t index, JS::HandleObject proto, JS::MutableHandleObject out);
        static bool ReadArgOptionalWrapperObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::HandleObject proto, JS::MutableHandleObject out);
        static bool ReadPropOptionalWrapperObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject proto, JS::MutableHandleObject out);

        static bool ReadObject(JSContext* cx, JS::HandleValue val, JS::MutableHandleObject out);
        static bool ReadArgObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::MutableHandleObject out);
        static bool ReadPropObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ReadArrayElementObject(JSContext* cx, JS::HandleObject arr, size_t index, JS::MutableHandleObject out);
        static bool ReadArgOptionalObject(JSContext* cx, const JS::HandleValueArray& argv, size_t idx, JS::MutableHandleObject out);
        static bool ReadPropOptionalObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleObject out);
        static bool ResolveValue(JSContext* cx, JS::HandleValue value, JS::MutableHandleValue out);
    };
}
