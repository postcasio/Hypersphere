#include "Job.h"

#include "../JSHelper2.h"
#include "Dispatch.h"

namespace HS::Script::Api
{
    void Job::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        if (data)
        {
            // clear any callback heap reference
            data->Callback = nullptr;
            delete data;
            JS::SetReservedSlot(obj, DataSlot, JS::UndefinedValue());
        }
        (void)gcx;
    }

    void Job::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Callback)
        {
            JS::TraceEdge(trc, &data->Callback, "Job::Callback");
        }
    }

    bool Job::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data());
        return true;
    }

    Job* Job::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Job* Job::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
            return nullptr;
        return Create(cx, obj);
    }

    bool Job::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Job cannot be constructed");
        return false;
    }

    bool Job::JSFuncDispose(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj)
        {
            args.rval().setUndefined();
            return true;
        }

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        data->Active = false;

        // Try to remove from dispatch's list (lowercase global)
        JS::RootedObject global(cx, JS::CurrentGlobalOrNull(cx));
        JS::RootedValue v(cx);
        if (JS_GetProperty(cx, global, "dispatch", &v) && v.isObject())
        {
            JS::RootedObject dispObj(cx, &v.toObject());
            if (JSHelper2::InstanceOf(cx, dispObj, Dispatch::Proto))
            {
                auto* disp = Dispatch::FromObject(dispObj);
                auto* ddata = disp->GetData();

                // Remove matching JS object from jobs
                for (auto it = ddata->Jobs.begin(); it != ddata->Jobs.end(); )
                {
                    JS::RootedObject jobObj(cx, *it);
                    if (jobObj)
                    {
                        JS::RootedValue jobVal(cx, JS::ObjectValue(*jobObj));
                        JS::RootedValue thisVal(cx, JS::ObjectValue(*thisObj));
                        if (jobVal == thisVal)
                        {
                            it = ddata->Jobs.erase(it);
                            continue;
                        }
                    }
                    ++it;
                }
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void Job::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
