#include "UIIntField.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include "../../../../ThirdParty/ImGui.h"
#include <climits>
#include "../../../../Application.h"

namespace HS::Script::Api::UI
{
    void UIIntField::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIIntField::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, "UIIntField::OnChangeCb");
        }
        // Trace the stored Value so JS engine can keep referenced objects alive (functions)
        if (!data->Value.isUndefined())
        {
            JS::TraceEdge(trc, &data->Value, "UIIntField::Value");
        }
    }

    UIIntField* UIIntField::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIIntField* UIIntField::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIIntField::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Id = "";
        data->Value = JS::Heap<JS::Value>{JS::Int32Value(0)};
        data->Min = INT_MIN;
        data->Max = INT_MAX;
        data->Step = 1;
        data->Drag = false;
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};
        // default editable
        data->ReadOnly = false;
        // default width unset
        data->Width = 0.0f;
        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JS::Value>& outValueHeap, string& outId,
                             int& outMin, int& outMax, int& outStep, bool& outDrag, bool& outReadOnly,
                             JS::Heap<JSObject*>& outOnChange, float& outWidth, string& outError)
    {
        outId.clear();
        outMin = INT_MIN;
        outMax = INT_MAX;
        outStep = 1;
        outOnChange = JS::Heap<JSObject*>{nullptr};
        outValueHeap = JS::Heap<JS::Value>{JS::Int32Value(0)};
        // ensure defaults
        outDrag = false;
        outReadOnly = false;
        outWidth = 0.0f;

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // 'value' can be either an int or a function; read it as a JS value
        JS::RootedValue tmpVal(cx);
        if (JS_GetProperty(cx, opts, "value", &tmpVal))
        {
            if ((tmpVal.isObject() && JS::IsCallable(&tmpVal.toObject())) || tmpVal.isNumber())
            {
                outValueHeap = JS::Heap<JS::Value>{tmpVal};
            }
            else if (tmpVal.isUndefined() || tmpVal.isNull())
            {
                outValueHeap = JS::Heap<JS::Value>{JS::Int32Value(0)};
            }
            else
            {
                outError = "value must be an int or a function";
                return false;
            }
        }

        if (!JSHelper2::ReadPropOptionalInt32(cx, opts, "min", reinterpret_cast<i32&>(outMin)))
        {
            outError = "min must be an int";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalInt32(cx, opts, "max", reinterpret_cast<i32&>(outMax)))
        {
            outError = "max must be an int";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalInt32(cx, opts, "step", reinterpret_cast<i32&>(outStep)))
        {
            outError = "step must be an int";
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
            outError = "width must be a number";
            return false;
        }

        return true;
    }

    bool UIIntField::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIIntField::Clasp, args))));

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;

            if (!ParseOptions(cx, v, data->Value, data->Id, data->Min, data->Max, data->Step, data->Drag,
                              data->ReadOnly, data->OnChangeCb, data->Width, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIIntField: %s", parseError.c_str());
                return false;
            }

        }
        else
        {
            JS_ReportErrorUTF8(cx, "UIIntField: options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIIntField::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIIntField::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        // Accept either an int or a function/value; store as JS::Value
        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isNumber())
        {
            data->Value = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "value must be an int or a function");
            return false;
        }

        return true;
    }

    bool UIIntField::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool UIIntField::JSGetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        args.rval().setInt32(FromObject(thisObj)->GetData()->Min);
        return true;
    }

    bool UIIntField::JSSetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Min))
        {
            JS_ReportErrorUTF8(cx, "min must be an int");
            return false;
        }

        return true;
    }

    bool UIIntField::JSGetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        args.rval().setInt32(FromObject(thisObj)->GetData()->Max);
        return true;
    }

    bool UIIntField::JSSetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Max))
        {
            JS_ReportErrorUTF8(cx, "max must be an int");
            return false;
        }

        return true;
    }

    bool UIIntField::JSGetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        args.rval().setInt32(FromObject(thisObj)->GetData()->Step);
        return true;
    }

    bool UIIntField::JSSetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgInt32(cx, args, 0, data->Step))
        {
            JS_ReportErrorUTF8(cx, "step must be an int");
            return false;
        }

        return true;
    }

    bool UIIntField::JSGetDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Drag);
        return true;
    }

    bool UIIntField::JSSetDrag(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIIntField::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->Width);
        return true;
    }

    bool UIIntField::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIIntField::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIIntField::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIIntField::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIIntField this object");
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
        int curValue = static_cast<int>(std::lround(resolvedNum));

        // If a width is set, apply it to the next item
        if (data->Width > 0.0f)
        {
            ImGui::SetNextItemWidth(data->Width);
        }

        if (data->Drag)
        {
            // DragInt doesn't take ImGuiInputTextFlags, so emulate readonly by disabling the widget
            if (data->ReadOnly)
            {
                ImGui::BeginDisabled();
                ImGui::DragInt((string("##") + data->Id).c_str(), &curValue, (float)data->Step, data->Min,
                               data->Max);
                ImGui::EndDisabled();
            }
            else
            {
                changed = ImGui::DragInt((string("##") + data->Id).c_str(), &curValue, (float)data->Step, data->Min,
                                         data->Max);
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
                changed = ImGui::InputInt((string("##") + data->Id).c_str(), &curValue, data->Step, data->Step * 10,
                                          flags);
            }
        }
        if (changed)
        {
            if (curValue < data->Min) curValue = data->Min;
            if (curValue > data->Max) curValue = data->Max;

            if (data->Value.isNumber())
            {
                // store back into the JS::Heap value as an int
                data->Value = JS::Int32Value(curValue);
            }

            if (data->OnChangeCb)
            {
                JS::RootedValueArray<1> argv(cx);
                argv[0].setInt32(curValue);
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

    void UIIntField::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
