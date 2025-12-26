#include "UIButton.h"
#include "../../JSHelper2.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../ThirdParty/ImGui.h"
#include "../../../Application.h"

namespace HS::Script::Api::UI
{
    void UIButton::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIButton::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnClickCb)
        {
            JS::TraceEdge(trc, &data->OnClickCb, "UIButton::OnClickCb");
        }
    }

    UIButton* UIButton::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIButton* UIButton::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIButton::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Label = "";
        data->Id = "";
        data->OnClickCb = JS::Heap<JSObject*>{nullptr};
        data->Active = false;

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, string& outLabel, string& outId,
                             JS::Heap<JSObject*>& outOnClick, bool& outActive, string& outError)
    {
        outLabel.clear();
        outId.clear();
        outOnClick = JS::Heap<JSObject*>{nullptr};
        outActive = false;

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }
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

        // optional boolean 'active'
        bool tmpActive = false;
        if (JSHelper2::ReadPropOptionalBool(cx, opts, "active", tmpActive))
        {
            outActive = tmpActive;
        }

        return true;
    }

    bool UIButton::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIButton::Clasp, args))));

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;

            bool active = false;
            if (!ParseOptions(cx, v, data->Label, data->Id, data->OnClickCb, active, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIButton: %s", parseError.c_str());
                return false;
            }

            data->Active = active;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UIButton: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIButton::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Label));
        return true;
    }

    bool UIButton::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIButton::JSGetOnClick(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIButton::JSSetOnClick(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIButton::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));

        return true;
    }

    // New getter/setter for 'active'
    bool UIButton::JSGetActive(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->Active);
        return true;
    }

    bool UIButton::JSSetActive(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        bool val = false;
        if (!JSHelper2::ReadArgBool(cx, args, 0, val))
        {
            JS_ReportErrorUTF8(cx, "active must be a boolean");
            return false;
        }

        data->Active = val;
        args.rval().setUndefined();
        return true;
    }

    bool UIButton::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIButton this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // If Active is true, force the background colors to the 'active' color variants
        int pushed = 0;
        if (data->Active)
        {
            ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
            pushed = 3;
        }

        bool clicked = ImGui::Button(data->Label.c_str());

        if (clicked && data->OnClickCb)
        {
            JS::RootedValueArray<0> argv(cx);
            JS::RootedValue rval(cx);

            if (!JSHelper2::CallFunction(cx, data->OnClickCb, argv, &rval))
            {
                if (pushed) ImGui::PopStyleColor(pushed);
                return false;
            }
        }

        if (pushed) ImGui::PopStyleColor(pushed);

        args.rval().setUndefined();
        return true;
    }

    void UIButton::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
