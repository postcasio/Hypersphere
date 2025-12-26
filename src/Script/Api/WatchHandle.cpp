#include "WatchHandle.h"

namespace HS::Script::Api
{
    void WatchHandle::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        if (data)
        {
            delete data;
            JS::SetReservedSlot(obj, DataSlot, JS::UndefinedValue());
        }
        (void)gcx;
    }

    void WatchHandle::Trace(JSTracer* trc, JSObject* obj)
    {
        (void)trc;
        (void)obj;
    }

    bool WatchHandle::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    WatchHandle* WatchHandle::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    WatchHandle* WatchHandle::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    WatchHandle* WatchHandle::Create(JSContext* cx, efsw::WatchID id)
    {
        auto* inst = Create(cx);
        if (!inst) return nullptr;
        inst->GetData()->Id = id;
        return inst;
    }

    bool WatchHandle::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "WatchHandle cannot be constructed");
        return false;
    }

    void WatchHandle::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}

