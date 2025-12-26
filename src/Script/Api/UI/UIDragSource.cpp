// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/UI/UIDragSource.cpp
#include "UIDragSource.h"
#include "../../JSHelper2.h"
#include "../../JSHelper.h"
#include <js/Array.h>
#include <imgui.h>

namespace HS::Script::Api::UI
{
    void UIDragSource::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIDragSource::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnDragCb)
        {
            JS::TraceEdge(trc, &data->OnDragCb, "UIDragSource::OnDragCb");
        }
        if (data->DragChild)
        {
            JS::TraceEdge(trc, &data->DragChild, "UIDragSource::DragChild");
        }

        UIContainer::Trace(trc, obj);
    }

    UIDragSource* UIDragSource::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UIDragSource* UIDragSource::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    bool UIDragSource::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Enabled = true;
        data->PayloadType = "";
        data->Flags = 0;
        data->PayloadData = "";
        data->OnDragCb = JS::Heap<JSObject*>{nullptr};
        data->DragChild = JS::Heap<JSObject*>{nullptr};
        data->Id = "";
        return UIContainer::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, bool& outEnabled, std::string& outPayloadType,
                             uint32_t& outFlags, std::string& outData, JS::Heap<JSObject*>& outOnDrag, JS::Heap<JSObject*>& outDragChild,
                             std::string& outId, std::string& outError)
    {
        outEnabled = true;
        outPayloadType.clear();
        outFlags = 0;
        outData.clear();
        outOnDrag = JS::Heap<JSObject*>{nullptr};
        outDragChild = JS::Heap<JSObject*>{nullptr};
        outId.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "enabled", outEnabled))
        {
            outError = "enabled must be a boolean";
            return false;
        }

        if (!JSHelper2::ReadPropString(cx, opts, "payloadType", outPayloadType))
        {
            outError = "payloadType is required and must be a string";
            return false;
        }

        uint32_t flags = 0;
        if (!JSHelper2::ReadPropOptionalUint32(cx, opts, "flags", flags))
        {
            outError = "flags must be a number";
            return false;
        }
        outFlags = flags;

        if (!JSHelper2::ReadPropOptionalString(cx, opts, "data", outData))
        {
            outError = "data must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onDrag", outOnDrag))
        {
            outError = "onDrag must be a function";
            return false;
        }

        // optional dragChild
        JS::RootedObject childObj(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, opts, "dragChild", &childObj))
        {
            outError = "dragChild must be an object";
            return false;
        }
        if (childObj)
        {
            outDragChild = JS::Heap<JSObject*>{childObj};
        }

        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        return true;
    }

    bool UIDragSource::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIDragSource::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc <= 0)
        {
            JS_ReportErrorUTF8(cx, "UIDragSource: options object with required 'id' is required");
            return false;
        }

        JS::RootedValue v(cx, args.get(0));
        std::string parseError;

        if (!ParseOptions(cx, v, data->Enabled, data->PayloadType, data->Flags, data->PayloadData, data->OnDragCb, data->DragChild, data->Id, parseError))
        {
            JS_ReportErrorUTF8(cx, "UIDragSource: %s", parseError.c_str());
            return false;
        }

        // optional children on options
        if (v.isObject())
        {
            JS::RootedObject opts(cx, &v.toObject());
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIDragSource: 'children' must be an Array if provided");
                return false;
            }

            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIDragSource::JSGetEnabled(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Enabled);
        return true;
    }

    bool UIDragSource::JSSetEnabled(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Enabled))
        {
            JS_ReportErrorUTF8(cx, "enabled must be a boolean");
            return false;
        }

        return true;
    }

    bool UIDragSource::JSGetPayloadType(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->PayloadType));
        return true;
    }

    bool UIDragSource::JSSetPayloadType(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->PayloadType))
        {
            JS_ReportErrorUTF8(cx, "payloadType must be a string");
            return false;
        }

        return true;
    }

    bool UIDragSource::JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Flags);
        return true;
    }

    bool UIDragSource::JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        uint32_t flags = 0;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, flags))
        {
            JS_ReportErrorUTF8(cx, "flags must be a number");
            return false;
        }
        data->Flags = flags;

        return true;
    }

    bool UIDragSource::JSGetData(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->PayloadData));
        return true;
    }

    bool UIDragSource::JSSetData(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->PayloadData))
        {
            JS_ReportErrorUTF8(cx, "data must be a string");
            return false;
        }

        return true;
    }

    bool UIDragSource::JSGetOnDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->OnDragCb)
        {
            args.rval().setObject(*data->OnDragCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIDragSource::JSSetOnDrag(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnDragCb))
        {
            JS_ReportErrorUTF8(cx, "onDrag must be a function");
            return false;
        }

        return true;
    }

    bool UIDragSource::JSGetDragChild(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->DragChild)
        {
            args.rval().setObject(*data->DragChild);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIDragSource::JSSetDragChild(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (argc <= 0 || args.get(0).isUndefined() || args.get(0).isNull())
        {
            data->DragChild = JS::Heap<JSObject*>{nullptr};
            args.rval().setUndefined();
            return true;
        }

        if (!args.get(0).isObject())
        {
            JS_ReportErrorUTF8(cx, "dragChild must be an object");
            return false;
        }

        JS::RootedObject childObj(cx, &args.get(0).toObject());
        data->DragChild = JS::Heap<JSObject*>{childObj};
        args.rval().setUndefined();
        return true;
    }

    bool UIDragSource::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDragSource this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!data->Enabled)
        {
            args.rval().setUndefined();
            return true;
        }

        // Render children manually (replicate UIContainer behavior)
        auto* containerData = UIContainer::FromObject(thisObj)->GetData();
        JS::RootedObject childrenObj(cx, containerData->Children);
        uint32_t len = 0;
        if (childrenObj && JS::GetArrayLength(cx, childrenObj, &len))
        {
            for (uint32_t i = 0; i < len; ++i)
            {
                JS::RootedValue elem(cx);
                if (!JS_GetElement(cx, childrenObj, i, &elem) || !elem.isObject()) continue;

                JS::RootedObject childObj(cx, &elem.toObject());
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> argv(cx);
                if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                {
                    return false;
                }
            }
        }

        // Push a unique ID for this drag source so ImGui item IDs are scoped.
        ImGui::PushID(data->Id.c_str());

        if (ImGui::BeginDragDropSource((ImGuiDragDropFlags)data->Flags))
        {
            // Determine payload data: prefer OnDrag callback if provided, otherwise use stored payload string
            std::string payloadStr = data->PayloadData;
            if (data->OnDragCb)
            {
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> argv(cx);
                if (!JSHelper2::CallFunction(cx, data->OnDragCb, argv, &rval))
                {
                    ImGui::EndDragDropSource();
                    ImGui::PopID();
                    return false;
                }

                if (rval.isString())
                {
                    JS::RootedString rstr(cx, rval.toString());
                    JS::UniqueChars chars = JS_EncodeStringToUTF8(cx, rstr);
                    if (chars)
                    {
                        payloadStr = chars.get();
                    }
                }
                else if (rval.isObject())
                {
                    JS::RootedObject pobj(cx, &rval.toObject());
                    std::string tmp;
                    if (JSHelper::GetPropertyString(cx, pobj, "data", tmp))
                    {
                        payloadStr = tmp;
                    }
                }
            }

            ImGui::SetDragDropPayload(data->PayloadType.c_str(), static_cast<const void*>(payloadStr.c_str()), payloadStr.size());

            // Optional: render a minimal preview (use payload string as text)
            // If a dragChild is provided, call its render method to produce the preview.
            if (data->DragChild)
            {
                JS::RootedObject childObj(cx, data->DragChild);
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> argv(cx);
                if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                {
                    ImGui::EndDragDropSource();
                    ImGui::PopID();
                    return false;
                }
            }
            else if (!payloadStr.empty())
            {
                ImGui::TextUnformatted(payloadStr.c_str());
            }

            ImGui::EndDragDropSource();
        }

        ImGui::PopID();

        args.rval().setUndefined();
        return true;
    }

    void UIDragSource::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                  StaticProperties, StaticMethods)};
    }
}

