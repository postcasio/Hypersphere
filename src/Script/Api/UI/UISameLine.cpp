#include "UISameLine.h"
#include <imgui.h>
#include <js/RootingAPI.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UISameLine::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UISameLine::Trace(JSTracer* trc, JSObject* obj)
    {
        // No heap fields to trace
    }

    UISameLine* UISameLine::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UISameLine* UISameLine::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UISameLine::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return UIWidget::InitPrivateData(cx, obj);
    }

    bool UISameLine::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UISameLine::Clasp, args))));
        args.rval().setObject(*thisObj);
        return true;
    }

    bool UISameLine::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UISameLine this object");
            return false;
        }

        // Call ImGui
        ImGui::SameLine();

        args.rval().setUndefined();
        return true;
    }

    void UISameLine::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
