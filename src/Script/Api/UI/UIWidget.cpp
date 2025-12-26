#include "UIWidget.h"
#include <js/Array.h>

namespace HS::Script::Api::UI
{
    void UIWidget::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIWidget::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace for base Widget
    }

    UIWidget* UIWidget::Create(JSContext* cx, JSObject* obj)
    {
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        inst->SetData(new Data{});

        return inst;
    }

    bool UIWidget::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        return true;
    }

    UIWidget* UIWidget::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        auto* inst = Create(cx, obj);

        return inst;
    }

    bool UIWidget::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Widget cannot be constructed directly");
        return false;
    }

    bool UIWidget::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        args.rval().setUndefined();
        return true;
    }

    void UIWidget::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
