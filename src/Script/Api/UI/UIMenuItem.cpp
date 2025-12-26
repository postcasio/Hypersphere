#include "UIMenuItem.h"
#include "../../JSHelper2.h"
#include <js/RootingAPI.h>
#include <js/Conversions.h>
#include "../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    void UIMenuItem::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIMenuItem::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnClickCb)
        {
            JS::TraceEdge(trc, &data->OnClickCb, "UIMenuItem::OnClickCb");
        }
    }

    UIMenuItem* UIMenuItem::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIMenuItem* UIMenuItem::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIMenuItem::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Label = "";
        data->OnClickCb = JS::Heap<JSObject*>{nullptr};

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, string& outLabel, JS::Heap<JSObject*>& outOnClick,
                             string& outError)
    {
        outLabel.clear();
        outOnClick = JS::Heap<JSObject*>{nullptr};

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropString(cx, opts, "label", outLabel))
        {
            outError = "label is required and must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onClick", outOnClick))
        {
            outError = "onClick must be a function";
            return false;
        }

        return true;
    }

    bool UIMenuItem::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIMenuItem::Clasp, args))));

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            JS::Heap<JSObject*> onClickHeap{nullptr};
            string label;

            if (!ParseOptions(cx, v, label, onClickHeap, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIMenuItem: %s", parseError.c_str());
                return false;
            }

            data->Label = label;
            if (onClickHeap)
            {
                data->OnClickCb = onClickHeap;
            }
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UIMenuItem: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIMenuItem::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Label));
        return true;
    }

    bool UIMenuItem::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Label))
        {
            JS_ReportErrorUTF8(cx, "label must be a string");
            return false;
        }

        return true;
    }

    bool UIMenuItem::JSGetOnClick(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnClickCb)
        {
            args.rval().setObject(*data->OnClickCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIMenuItem::JSSetOnClick(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnClickCb))
        {
            JS_ReportErrorUTF8(cx, "onClick must be a function");
            return false;
        }

        return true;
    }

    bool UIMenuItem::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenuItem this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        bool clicked = ImGui::MenuItem(data->Label.c_str());

        if (clicked && data->OnClickCb)
        {
            JS::RootedValueArray<0> argv(cx);
            JS::RootedValue rval(cx);

            if (!JSHelper2::CallFunction(cx, data->OnClickCb, argv, &rval))
            {
                return false;
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UIMenuItem::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}

