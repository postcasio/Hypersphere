// args:
// HS_TPL_WRAPPER_TYPE i.e. Vec2, IVec3
// HS_TPL_NATIVE_TYPE i.e. vec2, ivec3
// HS_TPL_COMPONENT_NATIVE_TYPE i.e. f32, i32
// HS_TPL_COMPONENT_SETTER i.e. setNumber, setInt32
// HS_TPL_COMPONENT_WRAPPER_TYPE i.e. Float, Int32
// HS_TPL_IMGUI_VARIANT Int2

#define HS_READ_PROP_OPTIONAL(type) JSHelper2::HS_CONCAT(ReadPropOptional, type)
#define HS_READ_ARG_OPTIONAL(type) JSHelper2::HS_CONCAT(ReadArgOptional, type)
#define IMGUI_FUNC(fieldType, type) ImGui::HS_CONCAT(fieldType, type)
#define HS_TPL_STRUCT_NAME HS_CONCAT3(UI, HS_TPL_WRAPPER_TYPE, Field)

namespace HS::Script::Api::UI
{
    void HS_TPL_STRUCT_NAME::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void HS_TPL_STRUCT_NAME::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        // Trace the stored Value so the JS engine keeps referenced objects alive (functions or objects)
        if (!data->Value.isUndefined())
        {
            JS::TraceEdge(trc, &data->Value, STR(HS_TPL_STRUCT_NAME) "::Value");
        }
        if (data->OnChangeCb)
        {
            JS::TraceEdge(trc, &data->OnChangeCb, STR(HS_TPL_STRUCT_NAME) "::OnChangeCb");
        }
    }

    HS_TPL_STRUCT_NAME* HS_TPL_STRUCT_NAME::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        return inst;
    }

    HS_TPL_STRUCT_NAME* HS_TPL_STRUCT_NAME::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool HS_TPL_STRUCT_NAME::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Id = "";
        data->Value = JS::Heap<JS::Value>{JS::UndefinedValue()};
        data->Min = INT_MIN;
        data->Max = INT_MAX;
        data->Step = 1;
        data->OnChangeCb = JS::Heap<JSObject*>{nullptr};
        data->Drag = false;
        data->Width = 0.0f;

        return UIWidget::InitPrivateData(cx, obj);
    }

    bool HS_TPL_STRUCT_NAME::ParseOptions(JSContext* cx, JS::HandleValue arg, JS::Heap<JS::Value>& outValueHeap, string& outId,
                             HS_TPL_COMPONENT_NATIVE_TYPE& outMin, HS_TPL_COMPONENT_NATIVE_TYPE& outMax, HS_TPL_COMPONENT_NATIVE_TYPE& outStep, JS::Heap<JSObject*>& outOnChange, bool& outDrag,
                             float& outWidth, string& outError)
    {
        outValueHeap = JS::Heap<JS::Value>{JS::UndefinedValue()};
        outId.clear();
        outMin = INT_MIN;
        outMax = INT_MAX;
        outStep = 1;
        outOnChange = JS::Heap<JSObject*>{nullptr};
        outDrag = false;
        // default width
        outWidth = 0.0f;

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        // 'value' can be either a wrapper object (Vec*) or a function returning one. Read it as a JS value.
        JS::RootedValue tmpVal(cx);
        if (JS_GetProperty(cx, opts, "value", &tmpVal))
        {
            if ((tmpVal.isObject() && JS::IsCallable(&tmpVal.toObject())) || tmpVal.isObject())
            {
                outValueHeap = JS::Heap<JS::Value>{tmpVal};
            }
            else if (tmpVal.isUndefined() || tmpVal.isNull())
            {
                // leave undefined
                outValueHeap = JS::Heap<JS::Value>{JS::UndefinedValue()};
            }
            else
            {
                outError = "value must be an object or a function returning an object";
                return false;
            }
        }

        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        if (!HS_READ_PROP_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, opts, "min", outMin))
        {
            outError = "min must be a number";
            return false;
        }
        if (!HS_READ_PROP_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, opts, "max", outMax))
        {
            outError = "max must be a number";
            return false;
        }
        if (!HS_READ_PROP_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, opts, "step", outStep))
        {
            outError = "step must be a number";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "drag", outDrag))
        {
            outError = "drag must be a boolean";
            return false;
        }
        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onChange", outOnChange))
        {
            outError = "onChange must be a function";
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

    bool HS_TPL_STRUCT_NAME::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &HS_TPL_STRUCT_NAME::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            if (!ParseOptions(cx, v, data->Value, data->Id, data->Min, data->Max, data->Step, data->OnChangeCb,
                              data->Drag, data->Width, parseError))
            {
                JS_ReportErrorUTF8(cx, STR(HS_TPL_STRUCT_NAME) ": %s", parseError.c_str());
                return false;
            }
        }
        else
        {
            JS_ReportErrorUTF8(cx, STR(HS_TPL_STRUCT_NAME) ": options argument is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        JS::RootedValue outVal(cx);
        outVal.set(data->Value);
        args.rval().set(outVal);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }


        auto* data = FromObject(thisObj)->GetData();

        // Accept either an object (wrapper) or a function; store as JS::Value so we can ResolveValue at render time
        JS::RootedValue v(cx, args.get(0));
        if ((v.isObject() && JS::IsCallable(&v.toObject())) || v.isObject() || v.isUndefined() || v.isNull())
        {
            data->Value = JS::Heap<JS::Value>{v};
        }
        else
        {
            JS_ReportErrorUTF8(cx, "value must be an object or a function returning an object");
            return false;
        }

        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Id));
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().HS_TPL_COMPONENT_SETTER(data->Min);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetMin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!HS_READ_ARG_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, args, 0, data->Min))
        {
            JS_ReportErrorUTF8(cx, "min must be a number");
            return false;
        }
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().HS_TPL_COMPONENT_SETTER(data->Max);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetMax(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!HS_READ_ARG_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, args, 0, data->Max))
        {
            JS_ReportErrorUTF8(cx, "max must be a number");
            return false;
        }
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().HS_TPL_COMPONENT_SETTER(data->Step);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetStep(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!HS_READ_ARG_OPTIONAL(HS_TPL_COMPONENT_WRAPPER_TYPE)(cx, args, 0, data->Step))
        {
            JS_ReportErrorUTF8(cx, "step must be a number");
            return false;
        }
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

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

    bool HS_TPL_STRUCT_NAME::JSSetOnChange(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnChangeCb))
        {
            JS_ReportErrorUTF8(cx, "onChange must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->Drag);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Drag))
        {
            JS_ReportErrorUTF8(cx, "drag must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Width);
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Width))
        {
            JS_ReportErrorUTF8(cx, "width must be a number");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool HS_TPL_STRUCT_NAME::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid " STR(HS_TPL_STRUCT_NAME) " this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        bool changed = false;

        // Resolve the stored value (it may be a function or a direct object)
        JS::RootedValue stored(cx, data->Value);
        JS::RootedValue resolved(cx);
        if (!JSHelper2::ResolveValue(cx, stored, &resolved))
        {
            return false; // ResolveValue reports exceptions
        }

        if (!resolved.isObject())
        {
            args.rval().setUndefined();
            return true;
        }

        auto* udata = HS_TPL_WRAPPER_TYPE::FromObject(&resolved.toObject())->GetData();
        HS_TPL_COMPONENT_NATIVE_TYPE* tmp = &udata->Value.x;

        if (data->Width != 0.0f)
        {
            ImGui::SetNextItemWidth(data->Width);
        }

        if (data->Drag)
        {
            changed = IMGUI_FUNC(Drag, HS_TPL_IMGUI_VARIANT)((string("##") + data->Id).c_str(), reinterpret_cast<HS_TPL_IMGUI_CAST*>(tmp),
                                      static_cast<float>(data->Step), static_cast<HS_TPL_IMGUI_CAST>(data->Min), static_cast<HS_TPL_IMGUI_CAST>(data->Max));
        }
        else
        {
            changed = IMGUI_FUNC(Drag, HS_TPL_IMGUI_VARIANT)((string("##") + data->Id).c_str(), reinterpret_cast<HS_TPL_IMGUI_CAST*>(tmp));
        }
        if (changed)
        {
            if (data->OnChangeCb)
            {
                JS::RootedValueArray<1> argv(cx);
                argv[0].set(resolved);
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

    void HS_TPL_STRUCT_NAME::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}

#undef HS_TPL_STRUCT_NAME
#undef HS_READ_PROP_OPTIONAL
