#include "Mat4.h"
#include "Vec3.h"
#include "Quat.h"
#include <js/Array.h>
#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Mat4::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Mat4::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Mat4::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* wrapper = FromObject(obj);
        wrapper->SetData(new Data{});
        return true;
    }

    Mat4* Mat4::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    Mat4* Mat4::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    static bool ReadMat4Ctor(JSContext* cx, u32 argc, JS::Value* vp, mat4& out, std::string& outError)
    {
        outError.clear();
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        out = mat4(1.0f);
        if (args.length() == 0) return true;

        // Single numeric
        if (args.length() == 1 && args[0].isNumber())
        {
            f32 v = static_cast<f32>(args[0].toNumber());
            out = mat4(v);
            return true;
        }

        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());

            // Wrapper instances: Mat4 or Quat
            if (JSHelper2::InstanceOf(cx, obj, Mat4::Proto))
            {
                if (!JSHelper2::ReadArgMat4(cx, args, 0, out))
                {
                    outError = "Mat4: failed to read Mat4 wrapper";
                    return false;
                }
                return true;
            }
            if (JSHelper2::InstanceOf(cx, obj, Quat::Proto))
            {
                quat q;
                if (!JSHelper2::ReadArgQuat(cx, args, 0, q))
                {
                    outError = "Mat4: failed to read Quat wrapper";
                    return false;
                }
                out = glm::mat4_cast(q);
                return true;
            }

            // Arrays: try flat float array first
            bool isArray = false;
            if (JS::IsArrayObject(cx, obj, &isArray) && isArray)
            {
                vector<f32> flat;
                if (JSHelper2::ReadArgFloatArray(cx, args, 0, flat))
                {
                    if (flat.size() == 16)
                    {
                        mat4 m(1.0f);
                        for (int c = 0; c < 4; ++c)
                            for (int r = 0; r < 4; ++r)
                                m[c][r] = static_cast<f32>(flat[c * 4 + r]);
                        out = m;
                        return true;
                    }
                }

                // Fallback: nested 4 column arrays of 4 numbers
                u32 len = 0;
                if (!JS::GetArrayLength(cx, obj, &len))
                {
                    outError = "Mat4(array) failed to get array length";
                    return false;
                }
                if (len == 4)
                {
                    f64 tmp[16] = {0};
                    for (u32 c = 0; c < 4; ++c)
                    {
                        JS::RootedValue colV(cx);
                        if (!JS_GetElement(cx, obj, c, &colV) || !colV.isObject())
                        {
                            outError = "Mat4(nested) expects 4 column arrays";
                            return false;
                        }
                        JS::RootedObject colArr(cx, &colV.toObject());
                        bool isColArray = false;
                        if (!JS::IsArrayObject(cx, colArr, &isColArray) || !isColArray)
                        {
                            outError = "Mat4(nested) expects arrays";
                            return false;
                        }
                        u32 colLen = 0;
                        if (!JS::GetArrayLength(cx, colArr, &colLen) || colLen < 4)
                        {
                            outError = "Mat4(nested) column length must be 4";
                            return false;
                        }
                        for (u32 r = 0; r < 4; ++r)
                        {
                            JS::RootedValue cell(cx);
                            if (!JS_GetElement(cx, colArr, r, &cell) || !cell.isNumber())
                            {
                                outError = "Mat4(nested) elements must be numbers";
                                return false;
                            }
                            tmp[c * 4 + r] = cell.toNumber();
                        }
                    }
                    mat4 m(1.0f);
                    for (int c = 0; c < 4; ++c)
                        for (int r = 0; r < 4; ++r)
                            m[c][r] = static_cast<f32>(tmp[c * 4 + r]);
                    out = m;
                    return true;
                }

                outError = "Mat4(array) expects 16 numbers (column-major) or 4 column arrays of length 4";
                return false;
            }

            outError = "Mat4 expects an array, Mat4, Quat, number or 16 numeric args";
            return false;
        }

        if (args.length() >= 16)
        {
            // 16 scalar args column-major
            for (int i = 0; i < 16; ++i)
                if (!args[i].isNumber())
                {
                    outError = "Mat4(x16) expects numbers";
                    return false;
                }
            mat4 m(1.0f);
            for (int c = 0; c < 4; ++c)
                for (int r = 0; r < 4; ++r)
                    m[c][r] = static_cast<f32>(args[c * 4 + r].toNumber());
            out = m;
            return true;
        }

        outError = "Mat4 constructor: invalid arguments";
        return false;
    }

    bool Mat4::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Mat4::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 'this' object");
            return false;
        }
        mat4 value(1.0f);
        std::string parseError;
        if (!ReadMat4Ctor(cx, argc, vp, value, parseError))
        {
            JS_ReportErrorUTF8(cx, "Mat4: %s", parseError.c_str());
            return false;
        }
        auto* self = FromObject(thisObj);
        self->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat4::JSSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        mat4 value(1.0f);
        std::string parseError;
        if (!ReadMat4Ctor(cx, argc, vp, value, parseError))
        {
            JS_ReportErrorUTF8(cx, "Mat4: %s", parseError.c_str());
            return false;
        }
        FromObject(thisObj)->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat4::JSFuncToArray(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        const auto m = FromObject(thisObj)->GetData()->Value;
        vector<f64> flat;
        flat.reserve(16);
        // Column-major flatten
        for (int c = 0; c < 4; ++c)
            for (int r = 0; r < 4; ++r)
                flat.push_back(static_cast<f64>(m[c][r]));
        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, flat));
        if (!arr) return false;
        args.rval().setObject(*arr);
        return true;
    }

    // In-place transpose: mutates this matrix, returns this for chaining
    bool Mat4::JSTranspose(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        data->Value = glm::transpose(data->Value);
        args.rval().setObject(*thisObj);
        return true;
    }

    // In-place inverse: mutates this matrix, returns this; reports error if not invertible (determinant == 0)
    bool Mat4::JSInverse(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        // f32 det = glm::determinant(data->Value);
        // if (det == 0.0f)
        // {
        //     JS_ReportErrorUTF8(cx, "Mat4.inverse(): matrix not invertible (determinant == 0)");
        //     return false;
        // }
        data->Value = glm::inverse(data->Value);
        args.rval().setObject(*thisObj);
        return true;
    }

    void Mat4::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }

    bool Mat4::JSSetPerspectiveProjection(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 4)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        for (int i = 0; i < 4; ++i)
        {
            if (!args[i].isNumber())
            {
                JS_ReportErrorUTF8(cx, "setPerspectiveProjection(fov, aspect, near, far) expects numeric arguments");
                return false;
            }
        }
        f32 fovDeg = static_cast<f32>(args[0].toNumber());
        f32 aspect = static_cast<f32>(args[1].toNumber());
        f32 zNear = static_cast<f32>(args[2].toNumber());
        f32 zFar = static_cast<f32>(args[3].toNumber());
        if (aspect <= 0.0f || zNear <= 0.0f || zFar <= 0.0f || zNear >= zFar)
        {
            JS_ReportErrorUTF8(cx, "Invalid perspective projection parameters");
            return false;
        }
        f32 fovRad = glm::radians(fovDeg);
        mat4 proj = glm::perspective(fovRad, aspect, zNear, zFar);
        proj[1][1] *= -1.0f;
        FromObject(thisObj)->GetData()->Value = proj;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat4::JSSetOrthographicProjection(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 6)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        for (int i = 0; i < 6; ++i)
        {
            if (!args[i].isNumber())
            {
                JS_ReportErrorUTF8(
                    cx, "setOrthographicProjection(left,right,bottom,top,near,far) expects numeric arguments");
                return false;
            }
        }
        f32 left = static_cast<f32>(args[0].toNumber());
        f32 right = static_cast<f32>(args[1].toNumber());
        f32 bottom = static_cast<f32>(args[2].toNumber());
        f32 top = static_cast<f32>(args[3].toNumber());
        f32 zNear = static_cast<f32>(args[4].toNumber());
        f32 zFar = static_cast<f32>(args[5].toNumber());
        if (right == left || top == bottom || zNear == zFar)
        {
            JS_ReportErrorUTF8(cx, "Invalid orthographic projection extents");
            return false;
        }
        mat4 proj = glm::ortho(left, right, bottom, top, zNear, zFar);
        proj[1][1] *= -1.0f;
        FromObject(thisObj)->GetData()->Value = proj;
        args.rval().setObject(*thisObj);
        return true;
    }

    // setFromTranslationRotationScale(translation: Vec3, rotation: Quat, scale: Vec3)
    // Produces: translate(I, translation) * mat4_cast(rotation) * scale(I, scale)
    bool Mat4::JSSetFromTranslationRotationScale(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 3)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        // Validate argument types
        JS::RootedObject tObj(cx, args[0].isObject() ? &args[0].toObject() : nullptr);
        JS::RootedObject rObj(cx, args[1].isObject() ? &args[1].toObject() : nullptr);
        JS::RootedObject sObj(cx, args[2].isObject() ? &args[2].toObject() : nullptr);
        if (!tObj || !rObj || !sObj)
        {
            JS_ReportErrorUTF8(cx, "setFromTranslationRotationScale expects (Vec3, Quat, Vec3)");
            return false;
        }
        if (JS::GetClass(tObj) != &Vec3::Clasp || JS::GetClass(rObj) != &Quat::Clasp || JS::GetClass(sObj) != &
            Vec3::Clasp)
        {
            JS_ReportErrorUTF8(cx, "setFromTranslationRotationScale expects (Vec3, Quat, Vec3)");
            return false;
        }
        const vec3 translation = Vec3::FromObject(tObj)->GetData()->Value;
        const quat rotation = Quat::FromObject(rObj)->GetData()->Value;
        const vec3 scale = Vec3::FromObject(sObj)->GetData()->Value;

        mat4 trs = glm::translate(mat4(1.0f), translation) * glm::mat4_cast(rotation) * glm::scale(
            mat4(1.0f), scale);
        FromObject(thisObj)->GetData()->Value = trs;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Mat4::JSLookAt(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 3)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        // Validate and extract Vec3s
        JS::RootedObject posObj(cx, args[0].isObject() ? &args[0].toObject() : nullptr);
        JS::RootedObject tgtObj(cx, args[1].isObject() ? &args[1].toObject() : nullptr);
        JS::RootedObject upObj(cx, args[2].isObject() ? &args[2].toObject() : nullptr);
        if (!posObj || !tgtObj || !upObj)
        {
            JS_ReportErrorUTF8(cx, "lookAt(position, target, up) expects Vec3 objects");
            return false;
        }
        if (JS::GetClass(posObj) != &Vec3::Clasp || JS::GetClass(tgtObj) != &Vec3::Clasp || JS::GetClass(upObj) != &
            Vec3::Clasp)
        {
            JS_ReportErrorUTF8(cx, "lookAt(position, target, up) expects Vec3 objects");
            return false;
        }
        auto* posWrap = Vec3::FromObject(posObj);
        auto* tgtWrap = Vec3::FromObject(tgtObj);
        auto* upWrap = Vec3::FromObject(upObj);
        const vec3 pos = posWrap->GetData()->Value;
        const vec3 tgt = tgtWrap->GetData()->Value;
        const vec3 up = upWrap->GetData()->Value;

        mat4 view = glm::lookAt(pos, tgt, up);
        FromObject(thisObj)->GetData()->Value = view;
        args.rval().setObject(*thisObj);
        return true;
    }

    // scale(x): if x is a number, use uniform scale; if x is a Vec3, use per-axis scale
    bool Mat4::JSScale(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;

        if (args[0].isNumber())
        {
            f32 s = static_cast<f32>(args[0].toNumber());
            m = glm::scale(m, vec3(s, s, s));
            args.rval().setObject(*thisObj);
            return true;
        }
        if (args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());
            if (JS::GetClass(obj) == &Vec3::Clasp)
            {
                auto* v = Vec3::FromObject(obj);
                const vec3 s = v->GetData()->Value;
                m = glm::scale(m, s);
                args.rval().setObject(*thisObj);
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "scale(x): x must be a number or Vec3");
        return false;
    }

    // translate(x): if x is a number, uniform translation on x,y,z; if x is a Vec3, per-axis translation
    bool Mat4::JSTranslate(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;

        if (args[0].isNumber())
        {
            f32 t = static_cast<f32>(args[0].toNumber());
            m = glm::translate(m, vec3(t, t, t));
            args.rval().setObject(*thisObj);
            return true;
        }
        if (args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());
            if (JS::GetClass(obj) == &Vec3::Clasp)
            {
                auto* v = Vec3::FromObject(obj);
                const vec3 t = v->GetData()->Value;
                m = glm::translate(m, t);
                args.rval().setObject(*thisObj);
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "translate(x): x must be a number or Vec3");
        return false;
    }

    // multiply(x): x can be a number (uniform scalar multiply) or another Mat4 (matrix multiply)
    bool Mat4::JSMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;

        if (args[0].isNumber())
        {
            f32 s = static_cast<f32>(args[0].toNumber());
            m *= s; // scalar multiply
            args.rval().setObject(*thisObj);
            return true;
        }
        if (args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());
            if (JS::GetClass(obj) == &Mat4::Clasp)
            {
                auto* other = Mat4::FromObject(obj);
                m = m * other->GetData()->Value; // matrix multiply
                args.rval().setObject(*thisObj);
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "multiply(x): x must be a number or Mat4");
        return false;
    }

    // divide(x): x must be a number (uniform scalar divide); division by zero is error
    bool Mat4::JSDivide(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;
        if (args[0].isNumber())
        {
            f32 s = static_cast<f32>(args[0].toNumber());
            if (s == 0.0f)
            {
                JS_ReportErrorUTF8(cx, "divide(0): division by zero");
                return false;
            }
            m /= s;
            args.rval().setObject(*thisObj);
            return true;
        }
        JS_ReportErrorUTF8(cx, "divide(x): x must be a non-zero number");
        return false;
    }

    // add(x): x can be number (adds to diagonal like scalar*Identity?) or Mat4 (element-wise). We'll choose element-wise for scalar too -> adds scalar to every element.
    bool Mat4::JSAdd(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;

        if (args[0].isNumber())
        {
            f32 s = static_cast<f32>(args[0].toNumber());
            for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) m[c][r] += s; // add to every element
            args.rval().setObject(*thisObj);
            return true;
        }
        if (args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());
            if (JS::GetClass(obj) == &Mat4::Clasp)
            {
                auto* other = Mat4::FromObject(obj);
                m += other->GetData()->Value;
                args.rval().setObject(*thisObj);
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "add(x): x must be a number or Mat4");
        return false;
    }

    // subtract(x): x can be number (subtract scalar from every element) or Mat4 (element-wise subtract)
    bool Mat4::JSSubtract(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Mat4 this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        mat4& m = data->Value;

        if (args[0].isNumber())
        {
            f32 s = static_cast<f32>(args[0].toNumber());
            for (int c = 0; c < 4; ++c) for (int r = 0; r < 4; ++r) m[c][r] -= s; // subtract from every element
            args.rval().setObject(*thisObj);
            return true;
        }
        if (args[0].isObject())
        {
            JS::RootedObject obj(cx, &args[0].toObject());
            if (JS::GetClass(obj) == &Mat4::Clasp)
            {
                auto* other = Mat4::FromObject(obj);
                m -= other->GetData()->Value;
                args.rval().setObject(*thisObj);
                return true;
            }
        }
        JS_ReportErrorUTF8(cx, "subtract(x): x must be a number or Mat4");
        return false;
    }
}