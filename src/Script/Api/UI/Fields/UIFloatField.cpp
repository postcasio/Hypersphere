#include "./UIFloatField.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include "../../../../ThirdParty/ImGui.h"
#include <cmath>
#include <cfloat>
#include "../../../../Application.h"

namespace HS::Script::Api::UI
{
    void UIFloatField::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        // delete data but do not need to manually manage JS::Heap contents; just delete the C++ data struct
        delete FromObject(obj)->GetData();
    }

    void UIFloatField::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, "UIFloatField::OnChangeCb");
        }
        // Trace the stored Value so JS engine can keep referenced objects alive (functions)
        if (!data->Value.isUndefined())
        {
            JS::TraceEdge(trc, &data->Value, "UIFloatField::Value");
        }
    }

    UIFloatField* UIFloatField::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIFloatField* UIFloatField::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIFloatField::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Id = "";
        data->Value = JS::DoubleValue(0.0);
        data->Min = -FLT_MAX;
        data->Max = FLT_MAX;
        data->Step = 0.1f;
        data->Drag = false;
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};
        // default editable
        data->ReadOnly = false;
        // default width unset
        data->Width = 0.0f;
        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, string& outId,
                             float& outMin, float& outMax, float& outStep, bool& outDrag, bool& outReadOnly,
                             JS::Heap<JSObject*>& outOnChange, JS::Heap<JS::Value>& outValueHeap, float& outWidth, string& outError)
    {
        outId.clear();
        outMin = -FLT_MAX;
        outMax = FLT_MAX;
        outStep = 0.1f;
        outOnChange = JS::Heap<JSObject*>{nullptr};
        outValueHeap = JS::Heap<JS::Value>{JS::DoubleValue(0.0)};
        outDrag = false;
        // optional boolean readOnly
        outReadOnly = false;
        // default width unset
        outWidth = 0.0f;

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // 'value' can be either a float or a function; read it as a JS value
        JS::RootedValue tmpVal(cx);
        if (JS_GetProperty(cx, opts, "value", &tmpVal))
        {
            if (tmpVal.isObject() && JS::IsCallable(&tmpVal.toObject()) || tmpVal.isNumber())
            {
                // function case
                outValueHeap = JS::Heap<JS::Value>{tmpVal};
            }
            else if (tmpVal.isUndefined() || tmpVal.isNull())
            {
                // undefined/null case; treat as 0.0
                outValueHeap = JS::Heap<JS::Value>{JS::DoubleValue(0.0)};
            }
            else
            {
                outError = "value must be a float or a function";
                return false;
            }
        }
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "min", outMin))
        {
            outError = "min must be a float";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "max", outMax))
        {
            outError = "max must be a float";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "step", outStep))
        {
            outError = "step must be a float";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "drag", outDrag))
        {
            outError = "drag must be a bool";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "readOnly", outReadOnly))
        {
            outError = "readOnly must be a bool";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChange))
        {
            outError = "onChange must be a function";
            return false;
        }
        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        // optional width
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "width", outWidth))
        {
            outError = "width must be a float";
            return false;
        }

        return true;
    }

    bool UIFloatField::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIFloatField::Clasp, args))));

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;

            if (!ParseOptions(cx, v, data->Id, data->Min, data->Max, data->Step, data->Drag,
                              data->ReadOnly, data->OnChangeCb, data->Value, data->Width, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIFloatField: %s", parseError.c_str());
                return false;
            }

        }
        else
        {
            JS_ReportErrorUTF8(cx, "UIFloatField: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIFloatField::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        // Return the stored JS value directly to JS
        JS::RootedValue outVal(cx);
        outVal.set(data->Value);
        args.rval().set(outVal);
        return true;
    }

    bool UIFloatField::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Accept either a float or a function/value; store as JS::Value
        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isNumber())
        {
            data->Value = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "value must be a float or a function");
            return false;
        }

        return true;
    }

    bool UIFloatField::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool UIFloatField::JSGetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Min);
        return true;
    }

    bool UIFloatField::JSSetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Min))
        {
            JS_ReportErrorUTF8(cx, "min must be a float");
            return false;
        }

        return true;
    }

    bool UIFloatField::JSGetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Max);
        return true;
    }

    bool UIFloatField::JSSetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Max))
        {
            JS_ReportErrorUTF8(cx, "max must be a float");
            return false;
        }

        return true;
    }

    bool UIFloatField::JSGetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Step);
        return true;
    }

    bool UIFloatField::JSSetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Step))
        {
            JS_ReportErrorUTF8(cx, "step must be a float");
            return false;
        }

        return true;
    }

    bool UIFloatField::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIFloatField::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        JS::RootedValue v(cx, args.get(0));
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeCb))
        {
            JS_ReportErrorUTF8(cx, "onChange must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIFloatField::JSGetDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Drag);
        return true;
    }

    bool UIFloatField::JSSetDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Drag))
        {
            JS_ReportErrorUTF8(cx, "drag must be a bool");
            return false;
        }

        return true;
    }

    bool UIFloatField::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Width);
        return true;
    }

    bool UIFloatField::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIFloatField::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIFloatField this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        ImGuiInputTextFlags flags = 0;
        if (data->ReadOnly)
        {
            flags |= ImGuiInputTextFlags_ReadOnly;
        }

        bool changed = false;
        // Resolve the stored JS value to a numeric value for display/editing.
        JS::RootedValue val{cx, data->Value};
        JS::RootedValue resolved(cx);
        if (!JSHelper2::ResolveValue(cx, val, &resolved))
        {
            return false; // ResolveValue reports exceptions
        }
        double resolvedNum = 0.0;
        if (resolved.isNumber()) resolvedNum = resolved.toNumber();
        float curValue = static_cast<float>(resolvedNum);

        // If a width is set, apply it to the next item
        if (data->Width > 0.0f)
        {
            ImGui::SetNextItemWidth(data->Width);
        }

        if (data->Drag)
        {
            if (data->ReadOnly)
            {
                ImGui::BeginDisabled();
                ImGui::DragFloat((string("##") + data->Id).c_str(), &curValue, data->Step, data->Min, data->Max,
                                 "%.3f");
                ImGui::EndDisabled();
            }
            else
            {
                changed = ImGui::DragFloat((string("##") + data->Id).c_str(), &curValue, data->Step, data->Min,
                                           data->Max, "%.3f");
            }
        }
        else
        {
            if (data->ReadOnly)
            {
                auto str = std::to_string(curValue);
                // Prepare buffer for ImGui
                std::vector<char> buf(str.size() + 1);
                memcpy(buf.data(), str.c_str(), str.length());
                buf[str.length()] = '\0';
                changed = ImGui::InputText((string("##") + data->Id).c_str(), buf.data(), buf.size(), flags);
            }
            else
            {
                changed = ImGui::InputFloat((string("##") + data->Id).c_str(), &curValue, data->Step,
                                            data->Step * 10.0f, "%.3f", flags);
            }
        }
        if (changed)
        {
            float clamped = glm::clamp(curValue, data->Min, data->Max);

            if (data->Value.isNumber())
            {
                // store back into the JS::Heap value
                data->Value = JS::DoubleValue(static_cast<double>(clamped));
            }

            if (data->OnChangeCb)
            {
                JS::RootedValueArray<1> argv(cx);
                argv[0].setNumber(clamped);
                JS::RootedValue rval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnChangeCb, argv, &rval))
                {
                    return false;
                }
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UIFloatField::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
