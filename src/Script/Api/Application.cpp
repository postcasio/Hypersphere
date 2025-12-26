#include "Application.h"

#include "Render/RenderContext.h"
#include "../../Application.h" // native HS::Application

#include "../JSHelper2.h"

namespace HS::Script::Api
{
    void Application::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Application::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        JS::TraceEdge(trc, &data->Window, "Application::Window");
        JS::TraceEdge(trc, &data->RenderContext, "Application::RenderContext");
        JS::TraceEdge(trc, &data->OnRenderCb, "Application::OnRenderCb");
        JS::TraceEdge(trc, &data->OnUpdateCb, "Application::OnUpdateCb");
    }

    bool Application::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    Application* Application::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    Application* Application::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        if (!obj)
        {
            return nullptr;
        }

        return Create(cx, obj);
    }

    bool Application::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Application cannot be constructed");
        return false;
    }

    bool Application::JSGetRenderContext(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!data->RenderContext)
        {
            data->RenderContext = RenderContext::AsObject(RenderContext::Create(cx));
        }

        args.rval().setObject(*data->RenderContext);

        return true;
    }

    bool Application::JSGetWindow(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!data->Window)
        {
            data->Window = Window::AsObject(Window::Create(cx));
        }

        args.rval().setObject(*data->Window);

        return true;
    }

    bool Application::JSFuncOnRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Application this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnRenderCb))
        {
            JS_ReportErrorUTF8(cx, "onRender must be a function");
            return false;
        }

        JS::RootedObject fn(cx, data->OnRenderCb);

        // Wire into native Application
        HS::Application::Instance().OnRender([cx, fn = JS::Heap<JSObject*>{fn.get()}]() mutable
        {
            JS::RootedValueArray<0> emptyArgs(cx);
            JS::RootedValue rval(cx);

            if (!JSHelper2::CallFunction(cx, fn, emptyArgs, &rval))
            {
                HS::Application::Instance().GetScriptHost().ReportAndClearException();
            }
        });

        args.rval().setUndefined();
        return true;
    }

    bool Application::JSFuncOnUpdate(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Application this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnUpdateCb))
        {
            JS_ReportErrorUTF8(cx, "onUpdate must be a function");
            return false;
        }

        JS::RootedObject fn(cx, data->OnUpdateCb);

        HS::Application::Instance().OnUpdate([cx, fn = JS::Heap<JSObject*>{fn.get()}](f32 dt) mutable
        {
            JS::RootedValueArray<1> updateArgs(cx);
            updateArgs[0].setDouble(dt);
            JS::RootedValue rval(cx);
            if (!JSHelper2::CallFunction(cx, fn, updateArgs, &rval))
            {
                HS::Application::Instance().GetScriptHost().ReportAndClearException();
            }
        });

        args.rval().setUndefined();
        return true;
    }

    void Application::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        JS::RootedValue appObj(cx, JS::ObjectValue(*AsObject(Create(cx))));

        JS_SetProperty(cx, global, "app", appObj);
    }
}
