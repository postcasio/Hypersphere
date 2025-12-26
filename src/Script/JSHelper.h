#pragma once

#include "JSEngine.h"
#include <string>
#include <string_view>
#include <vector>
#include <span>
// Include HS types for vec3/ivec3/uvec3
#include "../HS.h"
#include "../Log.h"

// Assert helper for JS API functions: if condition fails, report an error and return false from the caller.
#ifndef HS_JS_ASSERT
#define HS_JS_ASSERT(cx, cond, /*fmt*/...) do { \
    if (!(cond)) { \
        HS::Log::Error("JS Assertion Failed: " __VA_ARGS__); \
        JS_ReportErrorUTF8((cx), __VA_ARGS__); \
        return false; \
    } \
} while(0)
#endif

namespace HS::Script
{
    // Small helpers for reading JS object properties as typed C++ values.
    // Contract:
    // - Return true when the property exists and was converted to the requested type.
    // - Return false when the property is missing, has the wrong type, or a JS exception occurred.
    // - Functions do not report an error; they only return false. Callers can report if a field is required.
    struct JSHelper
    {
        // Generic value and existence checks
        static bool HasProperty(JSContext* cx, JS::HandleObject obj, const char* name, bool& outHas);
        static bool GetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::MutableHandleValue out);
        static bool SetPropertyValue(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleValue value);

        // Primitive conversions (getters)
        static bool GetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool& out);
        static bool GetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32& out);
        static bool GetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32& out);
        static bool GetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64& out);
        static bool GetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string& out);

        // Helper: convert JS string to std::string (UTF-8)
        static bool ToCString(JSContext* cx, JS::HandleString str, std::string& out);

        // New composite getters for vecN types
        static bool GetPropertyVec2(JSContext* cx, JS::HandleObject obj, const char* name, vec2& out);
        static bool GetPropertyVec3(JSContext* cx, JS::HandleObject obj, const char* name, vec3& out);
        static bool GetPropertyVec4(JSContext* cx, JS::HandleObject obj, const char* name, vec4& out);
        static bool GetPropertyIVec2(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec2& out);
        static bool GetPropertyIVec3(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec3& out);
        static bool GetPropertyIVec4(JSContext* cx, JS::HandleObject obj, const char* name, HS::ivec4& out);
        static bool GetPropertyUVec2(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec2& out);
        static bool GetPropertyUVec3(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec3& out);
        static bool GetPropertyUVec4(JSContext* cx, JS::HandleObject obj, const char* name, HS::uvec4& out);

        // Primitive setters
        static bool SetPropertyBool(JSContext* cx, JS::HandleObject obj, const char* name, bool value);
        static bool SetPropertyInt32(JSContext* cx, JS::HandleObject obj, const char* name, i32 value);
        static bool SetPropertyUint32(JSContext* cx, JS::HandleObject obj, const char* name, u32 value);
        static bool SetPropertyDouble(JSContext* cx, JS::HandleObject obj, const char* name, f64 value);
        static bool SetPropertyString(JSContext* cx, JS::HandleObject obj, const char* name, std::string_view value);

        // Object / Array helpers
        static bool GetPropertyObject(JSContext* cx, JS::HandleObject obj, const char* name,
                                      JS::MutableHandleObject out);
        static bool GetPropertyArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                     JS::MutableHandleObject outArray);
        static bool GetArrayLength(JSContext* cx, JS::HandleObject arrayObj, u32& outLen);
        static bool GetArrayElementValue(JSContext* cx, JS::HandleObject arrayObj, u32 index,
                                         JS::MutableHandleValue out);

        // Object / Array setters
        static bool SetPropertyObject(JSContext* cx, JS::HandleObject obj, const char* name, JS::HandleObject value);
        static bool SetPropertyArray(JSContext* cx, JS::HandleObject obj, const char* name,
                                     JS::HandleObject arrayValue);
        static bool SetArrayElementValue(JSContext* cx, JS::HandleObject arrayObj, u32 index,
                                         JS::HandleValue value);

        // Convenience readers for arrays of primitives
        static bool ReadStringArray(JSContext* cx, JS::HandleObject arrayObj, std::vector<std::string>& out);
        static bool ReadDoubleArray(JSContext* cx, JS::HandleObject arrayObj, std::vector<f64>& out);
        static bool ReadUint32Array(JSContext* cx, JS::HandleObject arrayObj, std::vector<u32>& out);

        // Read VecN values from Script Api instances only
        static bool ReadVec2(JSContext* cx, JS::HandleObject obj, vec2& out);
        static bool ReadIVec2(JSContext* cx, JS::HandleObject obj, HS::ivec2& out);
        static bool ReadUVec2(JSContext* cx, JS::HandleObject obj, HS::uvec2& out);
        static bool ReadVec2(JSContext* cx, JS::HandleValue value, vec2& out);
        static bool ReadIVec2(JSContext* cx, JS::HandleValue value, HS::ivec2& out);
        static bool ReadUVec2(JSContext* cx, JS::HandleValue value, HS::uvec2& out);

        static bool ReadVec3(JSContext* cx, JS::HandleObject obj, vec3& out);
        static bool ReadIVec3(JSContext* cx, JS::HandleObject obj, HS::ivec3& out);
        static bool ReadUVec3(JSContext* cx, JS::HandleObject obj, HS::uvec3& out);
        static bool ReadVec3(JSContext* cx, JS::HandleValue value, vec3& out);
        static bool ReadIVec3(JSContext* cx, JS::HandleValue value, HS::ivec3& out);
        static bool ReadUVec3(JSContext* cx, JS::HandleValue value, HS::uvec3& out);

        static bool ReadVec4(JSContext* cx, JS::HandleObject obj, vec4& out);
        static bool ReadIVec4(JSContext* cx, JS::HandleObject obj, HS::ivec4& out);
        static bool ReadUVec4(JSContext* cx, JS::HandleObject obj, HS::uvec4& out);
        static bool ReadVec4(JSContext* cx, JS::HandleValue value, vec4& out);
        static bool ReadIVec4(JSContext* cx, JS::HandleValue value, HS::ivec4& out);
        static bool ReadUVec4(JSContext* cx, JS::HandleValue value, HS::uvec4& out);

        // Read Mat/Quat values from Script Api instances only
        static bool ReadMat3(JSContext* cx, JS::HandleObject obj, mat3& out);
        static bool ReadMat4(JSContext* cx, JS::HandleObject obj, mat4& out);
        static bool ReadQuat(JSContext* cx, JS::HandleObject obj, quat& out);
        static bool ReadMat3(JSContext* cx, JS::HandleValue value, mat3& out);
        static bool ReadMat4(JSContext* cx, JS::HandleValue value, mat4& out);
        static bool ReadQuat(JSContext* cx, JS::HandleValue value, quat& out);

        // Array constructors (CreateArray helpers)
        // Returns a newly-created JS Array object (or nullptr on failure). Caller should root the returned pointer.
        static JSObject* CreateArray(JSContext* cx, const vec3& v);
        static JSObject* CreateArray(JSContext* cx, const ivec3& v);
        static JSObject* CreateArray(JSContext* cx, const uvec3& v);

        static JSObject* CreateArray(JSContext* cx, const vector<u32>& v);
        static JSObject* CreateArray(JSContext* cx, const vector<i32>& v);
        static JSObject* CreateArray(JSContext* cx, const vector<f32>& v);
        static JSObject* CreateArray(JSContext* cx, const vector<f64>& v);
        static JSObject* CreateArray(JSContext* cx, const vector<std::string>& v);

        // ArrayBuffer / TypedArray to byte-span helper
        // Accepts ArrayBuffer, SharedArrayBuffer, or any ArrayBufferView (TypedArray/DataView).
        // Returns a view over the underlying bytes. The caller must ensure the JS object is kept alive
        // and must not trigger GC while using the returned span.
        static bool GetArrayBufferOrViewSpan(JSContext* cx, JS::HandleValue value, std::span<u8>& outBytes);
        static bool GetArrayBufferOrViewSpan(JSContext* cx, JS::HandleObject obj, std::span<u8>& outBytes);
        static bool CallFunction(JSContext* cx, JS::HandleObject funcObj, const JS::HandleValueArray& argv,
                          JS::MutableHandleValue rval);
        static bool CallSuperMethod(JSContext* cx, JS::HandleObject thisObj, JS::HandleObject protoObj,
                                    const char* name, JS::HandleValueArray args, JS::MutableHandleValue rval);

        // Call a named method on an object if it exists. If the property is missing or not callable,
        // this function is a no-op and returns true. If a JS error occurs during lookup or call, it
        // returns false.
        static bool CallMethod(JSContext* cx, JS::HandleObject obj, const char* name,
                               const JS::HandleValueArray& argv, JS::MutableHandleValue rval);
    };
}
