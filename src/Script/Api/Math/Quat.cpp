#include "Quat.h"
#include <js/Array.h>
#include "Vec3.h"
#include "VecUtils.h"
#include "Mat3.h"

#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    void Quat::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Quat::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool Quat::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* w = FromObject(obj);
        w->SetData(new Data{});
        return true;
    }

    Quat* Quat::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    Quat* Quat::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    bool Quat::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Quat::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat 'this' object");
            return false;
        }

        quat value = quat(1.0f, 0.0f, 0.0f, 0.0f);

        // If single arg and it's a Quat wrapper, copy from that quat
        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject argObj(cx, &args[0].toObject());
            if (JSHelper2::InstanceOf(cx, argObj, Proto))
            {
                auto* src = FromObject(argObj);
                value = src->GetData()->Value;
                auto* self = FromObject(thisObj);
                self->GetData()->Value = value;
                args.rval().setObject(*thisObj);
                return true;
            }
        }

        // If single arg and it's a Mat3 wrapper, construct quat from the matrix
        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject argObj(cx, &args[0].toObject());
            if (JSHelper2::InstanceOf(cx, argObj, Mat3::Proto))
            {
                auto* matWrap = Mat3::FromObject(argObj);
                value = quat(matWrap->GetData()->Value);
                auto* self = FromObject(thisObj);
                self->GetData()->Value = value;
                args.rval().setObject(*thisObj);
                return true;
            }
        }

        // Fallback: read 4 float components (x,y,z,w or individual args)
        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 4, comps)) return false;

        value = quat{comps[3], comps[0], comps[1], comps[2]}; // glm::quat(w,x,y,z)

        auto* self = FromObject(thisObj);
        self->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Quat::JSGetX(JSContext* cx, unsigned, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(0, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        a.rval().setDouble(FromObject(o)->GetData()->Value.x);
        return true;
    }

    bool Quat::JSGetY(JSContext* cx, unsigned, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(0, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        a.rval().setDouble(FromObject(o)->GetData()->Value.y);
        return true;
    }

    bool Quat::JSGetZ(JSContext* cx, unsigned, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(0, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        a.rval().setDouble(FromObject(o)->GetData()->Value.z);
        return true;
    }

    bool Quat::JSGetW(JSContext* cx, unsigned, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(0, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        a.rval().setDouble(FromObject(o)->GetData()->Value.w);
        return true;
    }

    bool Quat::JSSetX(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        return JSHelper2::ReadArgFloat(cx, a, 0, FromObject(o)->GetData()->Value.x);
    }

    bool Quat::JSSetY(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        return JSHelper2::ReadArgFloat(cx, a, 0, FromObject(o)->GetData()->Value.y);
    }

    bool Quat::JSSetZ(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        return JSHelper2::ReadArgFloat(cx, a, 0, FromObject(o)->GetData()->Value.z);
    }

    bool Quat::JSSetW(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs a = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject o(cx, a.thisv().toObjectOrNull());
        if (!o)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        return JSHelper2::ReadArgFloat(cx, a, 0, FromObject(o)->GetData()->Value.w);
    }

    bool Quat::JSFuncToArray(JSContext* cx, unsigned, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(0, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }
        const auto q = FromObject(thisObj)->GetData()->Value;
        // External order [x,y,z,w]
        JS::RootedObject arr(cx, JSHelper2::CreateArray(cx, vector<f64>{q.x, q.y, q.z, q.w}));
        if (!arr) return false;
        args.rval().setObject(*arr);
        return true;
    }

    bool Quat::JSSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid Quat this object");
            return false;
        }

        // If single arg and it's a Quat wrapper, copy from that quat
        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject argObj(cx, &args[0].toObject());
            if (JSHelper2::InstanceOf(cx, argObj, Proto))
            {
                auto* src = FromObject(argObj);
                FromObject(thisObj)->GetData()->Value = src->GetData()->Value;
                args.rval().setObject(*thisObj);
                return true;
            }
        }

        // If single arg and it's a Mat3 wrapper, set quat from that matrix
        if (args.length() == 1 && args[0].isObject())
        {
            JS::RootedObject argObj(cx, &args[0].toObject());
            if (JSHelper2::InstanceOf(cx, argObj, Mat3::Proto))
            {
                auto* matWrap = Mat3::FromObject(argObj);
                FromObject(thisObj)->GetData()->Value = quat(matWrap->GetData()->Value);
                args.rval().setObject(*thisObj);
                return true;
            }
        }

        vector<f32> comps;
        if (!VecUtils::ReadFloatComponents(cx, argc, vp, 4, comps)) return false;
        quat value = quat{comps[3], comps[0], comps[1], comps[2]};

        FromObject(thisObj)->GetData()->Value = value;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Quat::JSAngleAxis(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Quat.angleAxis must be called as an instance method");
            return false;
        }
        if (!args.requireAtLeast(cx, "Quat.angleAxis", 2)) return false;
        if (!args[0].isNumber())
        {
            JS_ReportErrorUTF8(cx, "Quat.angleAxis first argument must be angle (number, radians)");
            return false;
        }
        if (!args[1].isObject() || JS::GetClass(&args[1].toObject()) != &Vec3::Clasp)
        {
            JS_ReportErrorUTF8(cx, "Quat.angleAxis second argument must be a Vec3 axis");
            return false;
        }
        f32 angle = static_cast<f32>(args[0].toNumber());
        auto* axisWrap = Vec3::FromObject(&args[1].toObject());
        vec3 axis = axisWrap->GetData()->Value;
        if (glm::length(axis) == 0.0f)
        {
            JS_ReportErrorUTF8(cx, "Quat.angleAxis axis must be non-zero");
            return false;
        }
        axis = glm::normalize(axis);
        quat q = glm::angleAxis(angle, axis); // glm stores w first
        FromObject(thisObj)->GetData()->Value = q;
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Quat::JSSetFromEulerAngles(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Quat.setFromEulerAngles must be called as an instance method");
            return false;
        }

        if (!args.requireAtLeast(cx, "Quat.setFromEulerAngles", 1)) return false;

        JS::RootedObject vecObj(cx);
        if (!JSHelper2::ReadArgVec3(cx, args, 0, &vecObj))
        {
            JS_ReportErrorUTF8(cx, "Quat.setFromEulerAngles expects a Vec3 of Euler angles (radians)");
            return false;
        }

        auto* vecData = Vec3::FromObject(vecObj)->GetData();

        // GLM's quat constructor from Euler angles (radians). This should be the inverse of glm::eulerAngles
        // used in Vec3::JSFuncEulerAngles, forming a round-trip for consistent conventions.
        quat q = quat(vecData->Value);

        FromObject(thisObj)->GetData()->Value = q;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Quat::JSMultiply(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Quat.multiply must be called as an instance method");
            return false;
        }
        if (!args.requireAtLeast(cx, "Quat.multiply", 1)) return false;
        if (!args[0].isObject() || JS::GetClass(&args[0].toObject()) != &Quat::Clasp)
        {
            JS_ReportErrorUTF8(cx, "Quat.multiply expects a Quat operand");
            return false;
        }
        auto* self = FromObject(thisObj);
        auto* other = FromObject(&args[0].toObject());
        quat a = self->GetData()->Value;
        quat b = other->GetData()->Value;
        // Quaternion multiplication (composition): result = a * b
        quat r = a * b;
        self->GetData()->Value = r;
        args.rval().setObject(*thisObj);
        return true;
    }

    void Quat::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
