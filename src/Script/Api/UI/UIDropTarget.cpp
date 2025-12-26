#include "UIDropTarget.h"
#include "../../JSHelper2.h"
#include "../../JSHelper.h"
#include <js/Array.h>
#include <imgui.h>

namespace HS::Script::Api::UI
{
    void UIDropTarget::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIDropTarget::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->OnDropCb)
        {
            JS::TraceEdge(trc, &data->OnDropCb, "UIDropTarget::OnDropCb");
        }

        UIContainer::Trace(trc, obj);
    }

    UIDropTarget* UIDropTarget::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UIDropTarget* UIDropTarget::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    bool UIDropTarget::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, bool& outEnabled, std::string& outPayloadType,
                             uint32_t& outFlags, JS::Heap<JSObject*>& outOnDrop, std::string& outId, std::string& outError)
    {
        outEnabled = true;
        outPayloadType.clear();
        outFlags = 0;
        outOnDrop = JS::Heap<JSObject*>{nullptr};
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

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onDrop", outOnDrop))
        {
            outError = "onDrop must be a function";
            return false;
        }

        // id is required and must be a string
        if (!JSHelper2::ReadPropString(cx, opts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        return true;
    }

    bool UIDropTarget::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIDropTarget::Clasp, args))));

        auto* data = FromObject(thisObj)->GetData();

        if (argc <= 0)
        {
            JS_ReportErrorUTF8(cx, "UIDropTarget: options object with required 'id' is required");
            return false;
        }

        JS::RootedValue v(cx, args.get(0));
        std::string parseError;

        if (!ParseOptions(cx, v, data->Enabled, data->PayloadType, data->Flags, data->OnDropCb, data->Id, parseError))
        {
            JS_ReportErrorUTF8(cx, "UIDropTarget: %s", parseError.c_str());
            return false;
        }

        // optional children on options
        if (v.isObject())
        {
            JS::RootedObject opts(cx, &v.toObject());
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIDropTarget: 'children' must be an Array if provided");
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

    bool UIDropTarget::JSGetEnabled(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Enabled);
        return true;
    }

    bool UIDropTarget::JSSetEnabled(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIDropTarget::JSGetPayloadType(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->PayloadType));
        return true;
    }

    bool UIDropTarget::JSSetPayloadType(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIDropTarget::JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setNumber(data->Flags);
        return true;
    }

    bool UIDropTarget::JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIDropTarget::JSGetOnDrop(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->OnDropCb)
        {
            args.rval().setObject(*data->OnDropCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UIDropTarget::JSSetOnDrop(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnDropCb))
        {
            JS_ReportErrorUTF8(cx, "onDrop must be a function");
            return false;
        }

        return true;
    }

    bool UIDropTarget::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDropTarget this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!data->Enabled)
        {
            args.rval().setUndefined();
            return true;
        }

        // Render children manually (replicate UIContainer behavior)
        auto* containerData = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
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

        // Push a unique ID for this drop target so ImGui item IDs are scoped.
        // ImGui::PushID(data->Id.c_str());

        if (ImGui::BeginDragDropTarget())
        {
            if (auto* payload = ImGui::AcceptDragDropPayload(data->PayloadType.c_str(), (ImGuiDragDropFlags)data->Flags))
            {
                if (data->OnDropCb)
                {
                    JS::RootedObject payloadObj(cx, JS_NewPlainObject(cx));
                    if (!payloadObj)
                    {
                        ImGui::EndDragDropTarget();
                        ImGui::PopID();
                        JS_ReportErrorUTF8(cx, "Failed to create payload object");
                        return false;
                    }

                    uint32_t size = static_cast<uint32_t>(payload->DataSize);
                    if (!JSHelper::SetPropertyUint32(cx, payloadObj, "size", size))
                    {
                        ImGui::EndDragDropTarget();
                        ImGui::PopID();
                        return false;
                    }

                    std::string dataStr(static_cast<const char*>(payload->Data), size);

                    if (!JSHelper::SetPropertyString(cx, payloadObj, "data", dataStr))
                    {
                        ImGui::EndDragDropTarget();
                        ImGui::PopID();
                        return false;
                    }

                    if (payload->DataType)
                    {
                        std::string typeStr(payload->DataType);
                        if (!JSHelper::SetPropertyString(cx, payloadObj, "type", typeStr))
                        {
                            ImGui::EndDragDropTarget();
                            ImGui::PopID();
                            return false;
                        }
                    }

                    JS::RootedValueArray<1> argv(cx);
                    argv[0].setObject(*payloadObj);
                    JS::RootedValue rval(cx);
                    if (!JSHelper2::CallFunction(cx, data->OnDropCb, argv, &rval))
                    {
                        ImGui::EndDragDropTarget();
                        ImGui::PopID();
                        return false;
                    }
                }
            }


            ImGui::EndDragDropTarget();
        }

        ImGui::Dummy({0, 0.0f});

        // ImGui::PopID();

        args.rval().setUndefined();
        return true;
    }

    void UIDropTarget::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };

        // Expose ImGui drag-drop flags as a global JS object `UIDragDropFlags`.
        JS::RootedObject dragDropFlags(cx, JS_NewPlainObject(cx));
        if (!dragDropFlags)
        {
            return;
        }

        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "None", static_cast<u32>(ImGuiDragDropFlags_None));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "SourceNoPreviewTooltip",
                                     static_cast<u32>(ImGuiDragDropFlags_SourceNoPreviewTooltip));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "SourceNoDisableHover",
                                     static_cast<u32>(ImGuiDragDropFlags_SourceNoDisableHover));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "SourceNoHoldToOpenOthers",
                                     static_cast<u32>(ImGuiDragDropFlags_SourceNoHoldToOpenOthers));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "SourceAllowNullID",
                                     static_cast<u32>(ImGuiDragDropFlags_SourceAllowNullID));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "SourceExtern",
                                     static_cast<u32>(ImGuiDragDropFlags_SourceExtern));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "PayloadAutoExpire",
                                     static_cast<u32>(ImGuiDragDropFlags_PayloadAutoExpire));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "PayloadNoCrossContext",
                                     static_cast<u32>(ImGuiDragDropFlags_PayloadNoCrossContext));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "PayloadNoCrossProcess",
                                     static_cast<u32>(ImGuiDragDropFlags_PayloadNoCrossProcess));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "AcceptBeforeDelivery",
                                     static_cast<u32>(ImGuiDragDropFlags_AcceptBeforeDelivery));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "AcceptNoDrawDefaultRect",
                                     static_cast<u32>(ImGuiDragDropFlags_AcceptNoDrawDefaultRect));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "AcceptNoPreviewTooltip",
                                     static_cast<u32>(ImGuiDragDropFlags_AcceptNoPreviewTooltip));
        JSHelper2::SetPropertyUint32(cx, dragDropFlags, "AcceptPeekOnly",
                                     static_cast<u32>(ImGuiDragDropFlags_AcceptPeekOnly));

        JS::RootedValue dragDropFlagsVal(cx, JS::ObjectValue(*dragDropFlags));
        JS_SetProperty(cx, global, "UIDragDropFlags", dragDropFlagsVal);
    }
}
