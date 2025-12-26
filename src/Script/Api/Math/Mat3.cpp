#include "Mat3.h"
#include <js/Array.h>
#include "Mat4.h"
#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Mat3::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Mat3::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Mat3::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* wrapper = FromObject(obj);
        wrapper->SetData(new Data{});
        return true;
    }

    Mat3* Mat3::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        // follow Vec3 pattern: initialize private data but don't bail out on failure here
        InitPrivateData(cx, obj);
        return inst;
    }

    Mat3* Mat3::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    static bool ReadMat3Ctor(JSContext* cx, u32 argc, JS::Value* vp, mat3& out, std::string& outError)
    {
        outError.clear();
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        out = mat3(1.0f);
        if (args.length() == 0) return true;

        // Single numeric
        if (args.length() == 1 && args[0].isNumber())
        {
            f32 v = static_cast<f32>(args[0].toNumber());
            out = mat3(v);
            return true;
        }

        // One-arg variants: array, nested arrays, or another Mat3/Mat4
        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());

            // Wrapper instances: prefer JSHelper2 readers for wrapper-to-native conversion
            if (JSHelper2::InstanceOf(cx, obj, Mat3::Proto))
            {
                auto* other = Mat3::FromObject(obj);
                out = other->GetData()->Value;
                return true;
            }
            if (JSHelper2::InstanceOf(cx, obj, Mat4::Proto))
            {
                auto* other = Mat4::FromObject(obj);
                out = mat3(other->GetData()->Value);
                return true;
            }

            // If it's an array, try flat float-array read first
            bool isArray = false;
            if (JS::IsArrayObject(cx, obj, &isArray) && isArray)
            {
                vector<f32> flat;
                if (JSHelper2::ReadArgFloatArray(cx, args, 0, flat))
                {
                    if (flat.size() == 9)
                    {
                        mat3 m(1.0f);
                        for (int c = 0; c < 3; ++c)
                            for (int r = 0; r < 3; ++r)
                                m[c][r] = static_cast<f32>(flat[c * 3 + r]);
                        out = m;
                        return true;
                    }
                }

                // Fallback: nested 3 column arrays of 3 numbers
                u32 len = 0;
                if (!JS::GetArrayLength(cx, obj, &len))
                {
                    outError = "Mat3(array) failed to get array length";
                    return false;
                }
                if (len == 3)
                {
                    f64 tmp[9] = {0};
                    for (u32 c = 0; c < 3; ++c)
                    {
                        JS::RootedValue colV(cx);
                        if (!JS_GetElement(cx, obj, c, &colV) || !colV.isObject())
                        {
                            outError = "Mat3(nested) expects 3 column arrays";
                            return false;
                        }
                        JS::RootedObject colArr(cx, &colV.toObject());
                        bool isColArray = false;
                        if (!JS::IsArrayObject(cx, colArr, &isColArray) || !isColArray)
                        {
                            outError = "Mat3(nested) expects arrays";
                            return false;
                        }
                        u32 colLen = 0;
                        if (!JS::GetArrayLength(cx, colArr, &colLen) || colLen < 3)
                        {
                            outError = "Mat3(nested) column length must be 3";
                            return false;
                        }
                        for (u32 r = 0; r < 3; ++r)
                        {
                            JS::RootedValue cell(cx);
                            if (!JS_GetElement(cx, colArr, r, &cell) || !cell.isNumber())
                            {
                                outError = "Mat3(nested) elements must be numbers";
                                return false;
                            }
                            tmp[c * 3 + r] = cell.toNumber();
                        }
                    }
                    mat3 m(1.0f);
                    for (int c = 0; c < 3; ++c)
                        for (int r = 0; r < 3; ++r)
                            m[c][r] = static_cast<f32>(tmp[c * 3 + r]);
                    out = m;
                    return true;
                }

                outError = "Mat3(array) expects 9 numbers (column-major) or 3 column arrays of length 3";
                return false;
            }

            outError = "Mat3 expects a Mat4, array, Mat3, number or 9 numeric args";
            return false;
        }

        // 9 scalar args (column-major)
        if (args.length() >= 9)
        {
            for (int i = 0; i < 9; ++i)
                if (!args[i].isNumber())
                {
                    outError = "Mat3(x9) expects numbers";
                    return false;
                }
            mat3 m(1.0f);
            for (int c = 0; c < 3; ++c)
                for (int r = 0; r < 3; ++r)
                    m[c][r] = static_cast<f32>(args[c * 3 + r].toNumber());
            out = m;
            return true;
        }

        outError = "Mat3 constructor: invalid arguments";
        return false;
    }

    bool Mat3::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Mat3::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat3 'this' object");
            return false;
        }
        mat3 value(1.0f);
        std::string parseError;
        if (!ReadMat3Ctor(cx, argc, vp, value, parseError))
        {
            JS_ReportErrorUTF8(cx, "Mat3: %s", parseError.c_str());
            return false;
        }
        auto* self = FromObject(thisObj);
        self->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat3::JSSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat3 this object");
            return false;
        }
        mat3 value(1.0f);
        std::string parseError;
        if (!ReadMat3Ctor(cx, argc, vp, value, parseError))
        {
            JS_ReportErrorUTF8(cx, "Mat3: %s", parseError.c_str());
            return false;
        }
        FromObject(thisObj)->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat3::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat3 this object");
            return false;
        }
        const auto m = FromObject(thisObj)->GetData()->Value;
        vector<f64> flat;
        flat.reserve(9);
        // Column-major flatten
        for (int c = 0; c < 3; ++c)
            for (int r = 0; r < 3; ++r)
                flat.push_back(static_cast<f64>(m[c][r]));
        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, flat));
        if (!arr) return false;
        args.rval().setObject(*arr);
        return true;
    }

    void Mat3::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}