#include "./UITextField.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include "../../../../ThirdParty/ImGui.h"
#include "../../../../Application.h"

namespace HS::Script::Api::UI
{
    void UITextField::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UITextField::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, "UITextField::OnChangeCb");
        }
        if (data->OnEnterCb)
        {
            JS::TraceEdge(trc, &data->OnEnterCb, "UITextField::OnEnterCb");
        }
        // Trace the stored Value so JS engine can keep referenced objects alive (functions)
        if (!data->Value.isUndefined())
        {
            JS::TraceEdge(trc, &data->Value, "UITextField::Value");
        }
    }

    UITextField* UITextField::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        auto* inst = Create(cx, obj);

        return inst;
    }

    UITextField* UITextField::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UITextField::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        data->Id = "";
        // default to empty string value
        data->Value = JS::Heap<JS::Value>{JS::StringValue(JS_NewStringCopyZ(cx, ""))};
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};
        data->OnEnterCb = JS::Heap<JSObject*>{nullptr};
        // default to editable
        data->ReadOnly = false;
        // default width unset
        data->Width = 0.0f;

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JS::Value>& outValue, std::string& outId,
                             JS::Heap<JSObject*>& outOnChange, JS::Heap<JSObject*>& outOnEnter, bool& outReadOnly,
                             float& outWidth, string& outError)
    {
        outId.clear();
        outValue = JS::Heap<JS::Value>{JS::StringValue(JS_NewStringCopyZ(cx, ""))};
        outOnChange = JS::Heap<JSObject*>{nullptr};
        outOnEnter = JS::Heap<JSObject*>{nullptr};
        outReadOnly = false;
        outWidth = 0.0f;
        outError.clear();

        if (!arg.isObject()) return true;

        JS::RootedObject opts(cx, &arg.toObject());

        // Read 'value' as either a string or a function
        JS::RootedValue tmpVal(cx);
        if (JS_GetProperty(cx, opts, "value", &tmpVal))
        {
            if ((tmpVal.isObject() && JS::IsCallable(&tmpVal.toObject())) || tmpVal.isString())
            {
                outValue = JS::Heap<JS::Value>{tmpVal};
            }
            else if (tmpVal.isUndefined() || tmpVal.isNull())
            {
                outValue = JS::Heap<JS::Value>{JS::StringValue(JS_NewStringCopyZ(cx, ""))};
            }
            else
            {
                outError = "value must be a string or a function";
                return false;
            }
        }

        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChange))
        {
            outError = "onChange must be a function";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onEnter", outOnEnter))
        {
            outError = "onEnter must be a function";
            return false;
        }
        // optional boolean readOnly
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "readOnly", outReadOnly))
        {
            outError = "readOnly must be a boolean";
            return false;
        }

        // optional width
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "width", outWidth))
        {
            outError = "width must be a number";
            return false;
        }

        return true;
    }

    bool UITextField::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UITextField::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            if (!ParseOptions(cx, v, data->Value, data->Id, data->OnChangeCb, data->OnEnterCb, data->ReadOnly,
                              data->Width, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIText: %s", parseError.c_str());
                return false;
            }

        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UITextField::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Return the stored JS value directly
        JS::RootedValue outVal(cx);
        outVal.set(data->Value);
        args.rval().set(outVal);
        return true;
    }

    bool UITextField::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isString())
        {
            data->Value = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "value must be a string or a function");
            return false;
        }

        return true;
    }

    bool UITextField::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UITextField::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UITextField::JSGetOnEnter(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnEnterCb)
        {
            args.rval().setObject(*data->OnEnterCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UITextField::JSSetOnEnter(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnEnterCb))
        {
            JS_ReportErrorUTF8(cx, "onEnter must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UITextField::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool UITextField::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Width);
        return true;
    }

    bool UITextField::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Width))
        {
            JS_ReportErrorUTF8(cx, "width must be a number");
            return false;
        }

        return true;
    }

    bool UITextField::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UITextField this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // Resolve the stored JS value to a string for display/editing.
        JS::RootedValue val{cx, data->Value};
        JS::RootedValue resolved(cx);
        if (!JSHelper2::ResolveValue(cx, val, &resolved))
        {
            return false; // ResolveValue reports exceptions
        }

        std::string curStr;

        if (!JSHelper2::ReadString(cx, resolved, curStr))
        {
            JS_ReportErrorUTF8(cx, "value function must return a string");
            return false;
        }

        // If a width is set, apply it to the next item
        if (data->Width > 0.0f)
        {
            ImGui::SetNextItemWidth(data->Width);
        }

        // Prepare buffer for ImGui
        const size_t minBuf = 256;
        size_t bufSize = std::max(minBuf, curStr.size() + 1);
        std::vector<char> buf(bufSize);
        memcpy(buf.data(), curStr.c_str(), curStr.size());
        buf[curStr.size()] = '\0';

        ImGuiInputTextFlags flags = 0;
        if (data->ReadOnly)
        {
            flags |= ImGuiInputTextFlags_ReadOnly;
        }
        if (data->OnEnterCb)
        {
            flags |= ImGuiInputTextFlags_EnterReturnsTrue;
        }

        bool isActive = (ImGui::GetID((string("##") + data->Id).c_str()) == ImGui::GetActiveID());
        if (isActive)
        {
            ImGui::PushStyleColor(ImGuiCol_FrameBg, ImGui::GetStyle().Colors[ImGuiCol_FrameBgActive]);
        }
        bool changed = ImGui::InputText((string("##") + data->Id).c_str(), buf.data(), bufSize, flags);
        if (isActive)
        {
            ImGui::PopStyleColor();
        }
        if (changed)
        {
            std::string newVal = std::string(buf.data());

            if (data->Value.isString())
            {
                // store back into the JS::Heap value as a string
                data->Value = JS::StringValue(JS_NewStringCopyZ(cx, newVal.c_str()));
            }

            if (data->OnChangeCb)
            {
                JS::RootedValueArray<1> argv(cx);
                JS::RootedString s(cx, JSHelper2::CreateString(cx, newVal));
                argv[0].setString(s);
                JS::RootedValue rval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnChangeCb, argv, &rval))
                {
                    return false;
                }
            }

            if (data->OnEnterCb)
            {
                JS::RootedValueArray<1> argv(cx);
                JS::RootedString s(cx, JSHelper2::CreateString(cx, newVal));
                argv[0].setString(s);
                JS::RootedValue rval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnEnterCb, argv, &rval))
                {
                    return false;
                }
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UITextField::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
