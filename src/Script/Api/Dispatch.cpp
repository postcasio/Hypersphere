#include "Dispatch.h"

#include "../JSHelper2.h"
#include "../JSEngine.h"
#include "../../Application.h"
#include "Job.h"

namespace HS::Script::Api
{
    void Dispatch::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        // clear contained JS::Heap objects, then free the private data
        data->Jobs.clear();
        delete data;

        Instance.reset();
    }

    void Dispatch::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        for (auto& jobObj : data->Jobs)
        {
            if (jobObj)
            {
                JS::TraceEdge(trc, &jobObj, "Dispatch::Job");
            }
        }
    }

    bool Dispatch::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    Dispatch* Dispatch::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Dispatch* Dispatch::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool Dispatch::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Dispatch cannot be constructed");
        return false;
    }

    bool Dispatch::JSFuncAfter(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Dispatch this object");
            return false;
        }

        auto* inst = FromObject(thisObj);
        auto* ddata = inst->GetData();

        i32 n = 0;
        if (!JSHelper2::ReadArgInt32(cx, args, 0, n))
        {
            JS_ReportErrorUTF8(cx, "Dispatch.after: first argument must be an integer");
            return false;
        }

        JS::Heap<JSObject*> fn{nullptr};
        if (!JSHelper2::ReadArgFunction(cx, args, 1, fn))
        {
            JS_ReportErrorUTF8(cx, "Dispatch.after: second argument must be a function");
            return false;
        }

        // create Job via helper
        auto* job = Job::Create(cx);
        if (!job)
        {
            JS_ReportErrorUTF8(cx, "Dispatch.after: failed to create Job object");
            return false;
        }

        auto* jdata = job->GetData();
        jdata->Callback = fn.get();
        jdata->Interval = n;
        jdata->Remaining = n;
        jdata->Repeat = false;
        jdata->Active = true;

        // Add JS object for job to dispatch list
        JS::RootedObject jobObj(cx, Job::AsObject(job));
        ddata->Jobs.emplace_back(jobObj);

        args.rval().setObject(*jobObj);
        return true;
    }

    bool Dispatch::JSFuncRepeat(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Dispatch this object");
            return false;
        }

        auto* inst = FromObject(thisObj);
        auto* ddata = inst->GetData();

        i32 n = 0;
        if (!JSHelper2::ReadArgInt32(cx, args, 0, n))
        {
            JS_ReportErrorUTF8(cx, "Dispatch.repeat: first argument must be an integer");
            return false;
        }

        JS::Heap<JSObject*> fn{nullptr};
        if (!JSHelper2::ReadArgFunction(cx, args, 1, fn))
        {
            JS_ReportErrorUTF8(cx, "Dispatch.repeat: second argument must be a function");
            return false;
        }

        // create Job via helper
        auto* job = Job::Create(cx);
        if (!job)
        {
            JS_ReportErrorUTF8(cx, "Dispatch.repeat: failed to create Job object");
            return false;
        }

        auto* jdata = job->GetData();
        jdata->Callback = fn.get();
        jdata->Interval = n;
        jdata->Remaining = n;
        jdata->Repeat = true;
        jdata->Active = true;

        // Add JS object for job to dispatch list
        JS::RootedObject jobObj(cx, Job::AsObject(job));
        ddata->Jobs.emplace_back(jobObj);

        args.rval().setObject(*jobObj);
        return true;
    }

    // Native method: process pending jobs for one frame. This is callable from C++.
    void Dispatch::ProcessFrame(JSContext* cx)
    {
        // Obtain stored singleton instance
        if (!Instance)
            return;

        JS::RootedObject dispObj(cx, Instance);
        if (!dispObj)
            return;

        auto* inst = FromObject(dispObj);
        if (!inst) return;

        auto* ddata = inst->GetData();

        std::vector<JS::Heap<JSObject*>> survivors;
        survivors.reserve(ddata->Jobs.size());

        for (auto& jobHeap : ddata->Jobs)
        {
            if (!jobHeap) continue;

            JS::RootedObject jobObj(cx, jobHeap);
            auto* job = Job::FromObject(jobObj);
            auto* jdata = job->GetData();

            if (!jdata->Active) continue;

            jdata->Remaining -= 1;
            if (jdata->Remaining <= 0)
            {
                JS::RootedObject fn(cx, jdata->Callback);
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> emptyArgs(cx);

                if (!JSHelper2::CallFunction(cx, fn, emptyArgs, &rval))
                {
                    HS::Application::Instance().GetScriptHost().ReportAndClearException();
                }

                if (jdata->Repeat && jdata->Active)
                {
                    jdata->Remaining = jdata->Interval;
                    survivors.emplace_back(jobObj);
                }
                else
                {
                    jdata->Active = false;
                }
            }
            else
            {
                survivors.emplace_back(jobObj);
            }
        }

        ddata->Jobs.swap(survivors);
    }

    void Dispatch::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Initialize Job prototype first
        Job::Initialize(cx, global);

        Proto = {cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};

        // Create singleton dispatch via the Create helper and add to global as 'dispatch'
        auto* inst = Dispatch::Create(cx);
        if (!inst) return;

        JS::RootedObject dispObj(cx, AsObject(inst));
        JS::RootedValue objVal(cx, JS::ObjectValue(*dispObj));
        JS_SetProperty(cx, global, "dispatch", objVal);

        // Store a persistent rooted reference to the singleton
        Instance = JS::PersistentRootedObject(cx, dispObj);
    }
}
