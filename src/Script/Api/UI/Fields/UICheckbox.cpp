#include "UICheckbox.h"
#include "../../../JSHelper2.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../../ThirdParty/ImGui.h"
#include "../../../../Application.h"

namespace HS::Script::Api::UI
{
    void UICheckbox::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UICheckbox::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, "UICheckbox::OnChangeCb");
        }
        // Trace the stored Checked value if it's not undefined
        if (!data->Checked.isUndefined())
        {
            JS::TraceEdge(trc, &data->Checked, "UICheckbox::Checked");
        }
    }

    UICheckbox* UICheckbox::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UICheckbox* UICheckbox::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UICheckbox::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Label = "";
        data->Id = "";
        // default to false
        data->Checked = JS::Heap<JS::Value>{JS::BooleanValue(false)};
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, string& outLabel, string& outId,
                             JS::Heap<JS::Value>& outChecked, JS::Heap<JSObject*>& outOnChange, string& outError)
    {
        outLabel.clear();
        outId.clear();
        outChecked = JS::Heap<JS::Value>{JS::BooleanValue(false)};
        outOnChange = JS::Heap<JSObject*>{nullptr};

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // label optional
        if (!JSHelper2::ReadPropOptionalString(cx, opts, "label", outLabel))
        {
            outError = "label must be a string";
            return false;
        }
        // id required
        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        // checked can be a boolean or a function; read raw property
        JS::RootedValue tmp(cx);
        if (JS_GetProperty(cx, opts, "checked", &tmp))
        {
            if (tmp.isObject() && JS::IsCallable(&tmp.toObject()))
            {
                outChecked = JS::Heap<JS::Value>{tmp};
            }
            else if (tmp.isBoolean())
            {
                outChecked = JS::Heap<JS::Value>{tmp};
            }
            else if (tmp.isUndefined() || tmp.isNull())
            {
                outChecked = JS::Heap<JS::Value>{JS::BooleanValue(false)};
            }
            else
            {
                outError = "checked must be a boolean or a function";
                return false;
            }
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChange)) {
            outError = "onChange must be a function";
            return false;
        }

        return true;
    }

    bool UICheckbox::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UICheckbox::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError = "";

            if (!ParseOptions(cx, v, data->Label, data->Id, data->Checked, data->OnChangeCb, parseError))
            {
                JS_ReportErrorUTF8(cx, "UICheckbox: %s", parseError.c_str());
                return false;
            }
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UICheckbox: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UICheckbox::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());


        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Label));
        return true;
    }

    bool UICheckbox::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UICheckbox::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnChangeCb)
        {
            args.rval().setObject(*data->OnChangeCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UICheckbox::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeCb))
        {
            JS_ReportErrorUTF8(cx, "onChange must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UICheckbox::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    static bool CallOnChange(JSContext* cx, UICheckbox::Data* data, JS::HandleObject thisObj)
    {
        if (!data->OnChangeCb) return true;

        JS::RootedValueArray<1> argv(cx);
        // resolve current checked value
        JS::RootedValue val(cx);
        val.set(data->Checked);
        JS::RootedValue resolved(cx);
        if (!JSHelper2::ResolveValue(cx, val, &resolved))
        {
            return false;
        }
        argv[0].setBoolean(resolved.isTrue());
        JS::RootedValue rval(cx);
        JS::RootedObject fnObj(cx, data->OnChangeCb);
        if (!JSHelper2::CallFunction(cx, fnObj, argv, &rval))
        {
            Application::Instance().GetScriptHost().ReportAndClearException();
            JS_ReportErrorUTF8(cx, "Failed to call onChange callback");
            return false;
        }

        return true;
    }

    bool UICheckbox::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UICheckbox this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        string label = data->Label.empty() ? "" : data->Label;

        label += "##";
        label += data->Id;

        // Resolve the stored checked value (could be boolean or function) each render
        JS::RootedValue val(cx, data->Checked);
        JS::RootedValue resolved(cx);
        if (!JSHelper2::ResolveValue(cx, val, &resolved))
        {
            return false; // ResolveValue reports exceptions
        }

        bool curChecked = false;
        if (resolved.isBoolean()) curChecked = resolved.toBoolean();

        bool changed = false;
        if (ImGui::Checkbox(label.c_str(), &curChecked))
        {
            changed = true;
        }

        if (changed)
        {
            // store back into the JS::Heap value as a boolean
            data->Checked = JS::Heap<JS::Value>{JS::BooleanValue(curChecked)};

            // call onChange if present. Use CallOnChange helper which resolves value again
            if (!CallOnChange(cx, data, thisObj))
            {
                return false;
            }
        }

        args.rval().setUndefined();
        return true;
    }

    bool UICheckbox::JSGetChecked(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Return the stored JS value directly
        JS::RootedValue out(cx);
        out.set(data->Checked);
        args.rval().set(out);
        return true;
    }

    bool UICheckbox::JSSetChecked(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isBoolean())
        {
            data->Checked = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "checked must be a boolean or a function");
            return false;
        }

        return true;
    }

    void UICheckbox::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
