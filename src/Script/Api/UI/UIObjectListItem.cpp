#include "UIObjectListItem.h"

#include <imgui.h>
#include <js/Array.h>
#include <js/Conversions.h>
#include <limits>
#include "../../JSHelper2.h"
#include "UIUtils.h"
#include "UITexture.h"
#include "UIMenu.h"
#include "../../JSHelper.h"
#include "../Math/UVec2.h"

namespace HS::Script::Api::UI
{
    // Render an icon value (string or UITexture) for a given size described by a Vec2 JS object.

    static bool RenderIcon(JSContext* cx, JS::HandleValue icon, uvec2 size)
    {
        if (icon.isString())
        {
            std::string iconPath;
            if (!JSHelper2::ReadString(cx, icon, iconPath))
            {
                JS_ReportErrorUTF8(cx, "icon string is invalid");
                return false;
            }
            // Use the provided size to influence font size for string icons (preserve previous larger-font behavior)

            ImGui::TextUnformatted(iconPath.c_str());

            return true;
        }

        if (icon.isObject())
        {
            JS::RootedObject iconObj(cx, &icon.toObject());
            if (JSHelper2::InstanceOf(cx, iconObj, UITexture::Proto))
            {
                // pass the provided Vec2 wrapper directly to the texture's render method
                JS::RootedValueArray<1> tv(cx);
                JS::RootedObject sizeObj(cx, UVec2::AsObject(UVec2::Create(cx, size)));
                tv[0].setObject(*sizeObj);

                JS::RootedValue trv(cx);
                if (!JSHelper2::CallMethod(cx, iconObj, "render", tv, &trv))
                {
                    return false;
                }
                return true;
            }
        }

        // nothing to render
        return true;
    }

    static bool ParseDragOptions(JSContext* cx, JS::HandleObject dopts, bool& outEnabled, std::string& outPayloadType,
                                 uint32_t& outFlags, std::string& outData, JS::Heap<JSObject*>& outOnDrag,
                                 JS::Heap<JSObject*>& outDragChild,
                                 std::string& outId,
                                 std::string& outError)
    {
        outEnabled = true;
        outPayloadType.clear();
        outFlags = 0;
        outData.clear();
        outOnDrag = JS::Heap<JSObject*>{nullptr};
        outDragChild = JS::Heap<JSObject*>{nullptr};
        outId.clear();

        if (!dopts)
        {
            outError = "dragSource must be an object";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalBool(cx, dopts, "enabled", outEnabled))
        {
            outError = "enabled must be a boolean";
            return false;
        }

        if (!JSHelper2::ReadPropString(cx, dopts, "payloadType", outPayloadType))
        {
            outError = "payloadType is required and must be a string";
            return false;
        }

        uint32_t flags = 0;
        if (!JSHelper2::ReadPropOptionalUint32(cx, dopts, "flags", flags))
        {
            outError = "flags must be a number";
            return false;
        }
        outFlags = flags;

        if (!JSHelper2::ReadPropOptionalString(cx, dopts, "data", outData))
        {
            outError = "data must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, dopts, "onDrag", outOnDrag))
        {
            outError = "onDrag must be a function";
            return false;
        }

        // optional dragChild object to render as preview
        JS::RootedObject childObj(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, dopts, "dragChild", &childObj))
        {
            outError = "dragChild must be an object";
            return false;
        }
        if (childObj)
        {
            outDragChild = JS::Heap<JSObject*>{childObj};
        }

        if (!JSHelper2::ReadPropString(cx, dopts, "id", outId))
        {
            outError = "id is required and must be a string";
            return false;
        }

        return true;
    }

    void UIObjectListItem::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIObjectListItem::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Id)
        {
            JS::TraceEdge(trc, &data->Id, "UIObjectListItem::Id");
        }
        if (!data->Icon.isUndefined())
        {
            JS::TraceEdge(trc, &data->Icon, "UIObjectListItem::Icon");
        }
        if (data->Details)
        {
            JS::TraceEdge(trc, &data->Details, "UIObjectListItem::Details");
        }
        if (data->OnSelectCb)
        {
            JS::TraceEdge(trc, &data->OnSelectCb, "UIObjectListItem::OnSelectCb");
        }
        if (data->ContextMenu)
        {
            JS::TraceEdge(trc, &data->ContextMenu, "UIObjectListItem::ContextMenu");
        }
        // trace optional drag callbacks
        if (data->DragOnDragCb)
        {
            JS::TraceEdge(trc, &data->DragOnDragCb, "UIObjectListItem::DragOnDragCb");
        }
        // trace optional drag child
        if (data->DragChild)
        {
            JS::TraceEdge(trc, &data->DragChild, "UIObjectListItem::DragChild");
        }
        UIContainer::Trace(trc, obj);
    }

    bool UIObjectListItem::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->Icon = JS::UndefinedValue();
        data->Details = JS::Heap<JSObject*>{nullptr};
        data->OnSelectCb = JS::Heap<JSObject*>{nullptr};
        data->ContextMenu = JS::Heap<JSObject*>{nullptr};
        data->DragOnDragCb = JS::Heap<JSObject*>{nullptr};
        data->HasDragSource = false;
        data->DragChild = JS::Heap<JSObject*>{nullptr};
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIObjectListItem* UIObjectListItem::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIObjectListItem* UIObjectListItem::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, std::string& outLabel, JS::Heap<JSObject*>& outId,
                             JS::Heap<JS::Value>& outIcon, JS::Heap<JSObject*>& outDetails,
                             JS::Heap<JSObject*>& outOnSelect,
                             JS::Heap<JSObject*>& outContextMenu,
                             std::string& outError, bool& outHasDrag, bool& outDragEnabled,
                             std::string& outDragPayloadType,
                             uint32_t& outDragFlags, std::string& outDragData, JS::Heap<JSObject*>& outDragOnDrag,
                             JS::Heap<JSObject*>& outDragChild,
                             std::string& outDragId)
    {
        outLabel.clear();
        outId = nullptr;
        outIcon = JS::UndefinedValue();
        outDetails = nullptr;
        outOnSelect = nullptr;
        outContextMenu = nullptr;
        outError.clear();
        outHasDrag = false;
        outDragEnabled = false;
        outDragPayloadType.clear();
        outDragFlags = 0;
        outDragData.clear();
        outDragOnDrag = JS::Heap<JSObject*>{nullptr};
        outDragChild = JS::Heap<JSObject*>{nullptr};
        outDragId.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropOptionalString(cx, opts, "label", outLabel))
        {
            outError = "label must be a string";
            return false;
        }

        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadPropOptionalObject(cx, opts, "id", &idObj))
        {
            outError = "id must be a UIID";
            return false;
        }
        if (idObj)
        {
            outId = JS::Heap<JSObject*>{idObj};
        }

        JS::RootedValue iconVal(cx);
        if (!JS_GetProperty(cx, opts, "icon", &iconVal))
        {
            outError = "failed to read icon property";
            return false;
        }
        if (!iconVal.isUndefined() && !iconVal.isNull())
        {
            // accept string or UITexture instance
            if (iconVal.isString() || (iconVal.isObject() && JSHelper2::InstanceOf(
                cx, JS::RootedObject(cx, &iconVal.toObject()), UITexture::Proto)))
            {
                outIcon = JS::Heap<JS::Value>{iconVal};
            }
            else
            {
                outError = "icon must be a string or UITexture";
                return false;
            }
        }

        JS::RootedObject detObj(cx);
        if (!JSHelper2::ReadPropOptionalArray(cx, opts, "details", &detObj))
        {
            outError = "details must be an array";
            return false;
        }
        if (detObj)
        {
            outDetails = JS::Heap<JSObject*>{detObj};
        }

        if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onSelect", outOnSelect))
        {
            outError = "onSelect must be a function";
            return false;
        }

        // optional contextMenu: UIMenu instance
        JS::RootedObject contextMenuObj(cx);
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "contextMenu", UIMenu::Proto, &contextMenuObj))
        {
            outError = "contextMenu must be a UIMenu";
            return false;
        }
        if (contextMenuObj)
        {
            outContextMenu = JS::Heap<JSObject*>{contextMenuObj};
        }

        // optional dragSource object
        JS::RootedValue dragVal(cx);
        if (!JS_GetProperty(cx, opts, "dragSource", &dragVal))
        {
            outError = "failed to read dragSource property";
            return false;
        }
        if (!dragVal.isUndefined() && !dragVal.isNull())
        {
            if (!dragVal.isObject())
            {
                outError = "dragSource must be an object";
                return false;
            }

            JS::RootedObject dopts(cx, &dragVal.toObject());

            if (!ParseDragOptions(cx, dopts, outDragEnabled, outDragPayloadType, outDragFlags, outDragData,
                                  outDragOnDrag, outDragChild, outDragId, outError))
            {
                return false;
            }
            outHasDrag = true;
        }

        return true;
    }

    bool UIObjectListItem::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(
            cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIObjectListItem::Clasp, args))));

        if (argc > 0)
        {
            auto* data = FromObject(thisObj)->GetData();
            JS::RootedValue v(cx, args.get(0));
            std::string label;
            JS::Heap<JSObject*> id{nullptr};
            JS::Heap<JS::Value> icon{JS::UndefinedValue()};
            JS::Heap<JSObject*> details{nullptr};
            JS::Heap<JSObject*> onSelect{nullptr};
            JS::Heap<JSObject*> contextMenu{nullptr};
            bool hasDrag = false;
            bool dragEnabled = false;
            std::string dragPayloadType;
            uint32_t dragFlags = 0;
            std::string dragData;
            JS::Heap<JSObject*> dragOnDrag{nullptr};
            JS::Heap<JSObject*> dragChild{nullptr};
            std::string dragId;
            std::string parseError;

            if (!ParseOptions(cx, v, label, id, icon, details, onSelect, contextMenu, parseError, hasDrag, dragEnabled,
                              dragPayloadType, dragFlags, dragData, dragOnDrag, dragChild, dragId))
            {
                JS_ReportErrorUTF8(cx, "UIObjectListItem: %s", parseError.c_str());
                return false;
            }


            data->Label = label;
            data->Id = id;
            data->Icon = icon;
            data->Details = details;
            data->OnSelectCb = onSelect;
            data->ContextMenu = contextMenu;

            if (hasDrag)
            {
                data->HasDragSource = true;
                data->DragEnabled = dragEnabled;
                data->DragPayloadType = dragPayloadType;
                data->DragFlags = dragFlags;
                data->DragPayloadData = dragData;
                data->DragOnDragCb = dragOnDrag;
                data->DragId = dragId;
                data->DragChild = dragChild;
            }

            // optional children
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIObjectListItem: 'children' must be an Array if provided");
                    return false;
                }

                if (childrenHeap)
                {
                    auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                    cdata->Children = JS::Heap<JSObject*>{childrenHeap};
                }
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIObjectListItem::JSGetDragSource(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!data->HasDragSource)
        {
            args.rval().setUndefined();
            return true;
        }

        // create a new plain object that matches UIDragSource's properties (without children)
        JS::RootedObject outObj(cx, JS_NewPlainObject(cx));
        JS::RootedValue vEnabled(cx, JS::BooleanValue(data->DragEnabled));
        JS::RootedValue vPT(cx, JS::StringValue(JSHelper2::CreateString(cx, data->DragPayloadType)));
        JS::RootedValue vData(cx, JS::StringValue(JSHelper2::CreateString(cx, data->DragPayloadData)));
        JS::RootedValue vId(cx, JS::StringValue(JSHelper2::CreateString(cx, data->DragId)));

        JS_SetProperty(cx, outObj, "enabled", vEnabled);
        JS_SetProperty(cx, outObj, "payloadType", vPT);
        JS::RootedValue vFlags(cx, JS::NumberValue(data->DragFlags));
        JS_SetProperty(cx, outObj, "flags", vFlags);
        JS_SetProperty(cx, outObj, "data", vData);
        JS_SetProperty(cx, outObj, "id", vId);
        if (data->DragOnDragCb)
        {
            JS::RootedValue vCb(cx, JS::ObjectValue(*data->DragOnDragCb));
            JS_SetProperty(cx, outObj, "onDrag", vCb);
        }
        if (data->DragChild)
        {
            JS::RootedValue vChild(cx, JS::ObjectValue(*data->DragChild));
            JS_SetProperty(cx, outObj, "dragChild", vChild);
        }

        args.rval().setObject(*outObj);
        return true;
    }

    bool UIObjectListItem::JSSetDragSource(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (argc <= 0 || args.get(0).isUndefined() || args.get(0).isNull())
        {
            // clear drag source
            data->HasDragSource = false;
            data->DragOnDragCb = JS::Heap<JSObject*>{nullptr};
            data->DragPayloadType.clear();
            data->DragPayloadData.clear();
            data->DragFlags = 0;
            data->DragEnabled = false;
            data->DragId.clear();
            data->DragChild = JS::Heap<JSObject*>{nullptr};
            args.rval().setUndefined();
            return true;
        }

        JS::RootedValue v(cx, args.get(0));
        if (!v.isObject())
        {
            JS_ReportErrorUTF8(cx, "dragSource must be an object");
            return false;
        }

        JS::RootedObject dopts(cx, &v.toObject());
        std::string parseErr;
        bool dragEnabled = false;
        std::string dragPayloadType;
        uint32_t dragFlags = 0;
        std::string dragData;
        JS::Heap<JSObject*> dragOnDrag{nullptr};
        JS::Heap<JSObject*> dragChild{nullptr};
        std::string dragId;

        if (!ParseDragOptions(cx, dopts, dragEnabled, dragPayloadType, dragFlags, dragData, dragOnDrag, dragChild, dragId,
                          parseErr))
        {
            JS_ReportErrorUTF8(cx, "dragSource: %s", parseErr.c_str());
            return false;
        }

        data->HasDragSource = true;
        data->DragEnabled = dragEnabled;
        data->DragPayloadType = dragPayloadType;
        data->DragFlags = dragFlags;
        data->DragPayloadData = dragData;
        data->DragOnDragCb = dragOnDrag;
        data->DragId = dragId;
        data->DragChild = dragChild;

        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        std::string label = data->Label;
        JS::RootedString str(cx, JSHelper2::CreateString(cx, label));
        args.rval().setString(str);
        return true;
    }

    bool UIObjectListItem::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadArgString(cx, args, 0, data->Label))
        {
            JS_ReportErrorUTF8(cx, "label must be a string");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->Id)
        {
            args.rval().setObject(*data->Id);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    bool UIObjectListItem::JSSetIcon(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedValue v(cx, args.get(0));
        if (v.isString() || (v.isObject() && JSHelper2::InstanceOf(cx, JS::RootedObject(cx, &v.toObject()),
                                                                   UITexture::Proto)))
        {
            data->Icon = v;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "icon must be a string or UITexture");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSGetDetails(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->Details)
        {
            args.rval().setObject(*data->Details);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIObjectListItem::JSSetDetails(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedObject arrObj(cx);
        if (!JSHelper2::ReadArgArray(cx, args, 0, &arrObj))
        {
            JS_ReportErrorUTF8(cx, "details must be an array");
            return false;
        }
        data->Details = JS::Heap<JSObject*>{arrObj};
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSGetOnSelect(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->OnSelectCb)
        {
            args.rval().setObject(*data->OnSelectCb);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIObjectListItem::JSSetOnSelect(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnSelectCb))
        {
            JS_ReportErrorUTF8(cx, "onSelect must be a function");
            return false;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSGetContextMenu(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->ContextMenu)
        {
            args.rval().setObject(*data->ContextMenu);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIObjectListItem::JSSetContextMenu(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject menuObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, UIMenu::Proto, &menuObj))
        {
            JS_ReportErrorUTF8(cx, "contextMenu must be a UIMenu");
            return false;
        }

        if (menuObj)
        {
            data->ContextMenu = JS::Heap<JSObject*>{menuObj};
        }
        else
        {
            data->ContextMenu = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIObjectListItem::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIObjectListItem this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        int mode = 0;
        uvec2 iconSize{16, 16};
        if (argc > 0)
        {
            if (!JSHelper2::ReadArgInt32(cx, args, 0, mode))
            {
                JS_ReportErrorUTF8(cx, "mode must be an integer");
                return false;
            }

            if (!JSHelper2::ReadArgUVec2(cx, args, 1, iconSize))
            {
                JS_ReportErrorUTF8(cx, "size must be a UVec2 instance");
                return false;
            }
        }


        auto* idData = UIID::FromObject(data->Id)->GetData();
        ImGui::PushID(idData->GetID());

        // Use an ImDrawListSplitter so we can render the item in channel 1
        // and then draw background/rectangles in channel 0 before merging.
        ImDrawList* drawList = ImGui::GetWindowDrawList();
        ImDrawListSplitter splitter;
        splitter.Split(drawList, 2);
        // render main item into channel 1
        splitter.SetCurrentChannel(drawList, 1);

        ImVec2 itemStartPos = ImGui::GetCursorScreenPos();
        ImVec2 itemEndPos{};
        // compute available width for centering within column
        ImVec2 avail = ImGui::GetContentRegionAvail();

        // Render differently based on mode
        if (mode == 0) // Icons
        {
            // draw icon and label centered
            ImGui::BeginGroup();
            itemEndPos = itemStartPos + ImVec2(avail.x, ImGui::GetTextLineHeightWithSpacing() + (iconSize.y * 1.1f)+ ImGui::GetStyle().ItemSpacing.y);

            // render the icon centered inside the reserved box
            if (!data->Icon.isUndefined())
            {
                ImGui::PushFont(nullptr, iconSize.x * 0.9f);
                JS::RootedValue icon(cx, data->Icon);

                // If it's a string, measure text size so we can center it inside the box
                bool isString = icon.isString();
                std::string strVal;
                ImVec2 textSize(0, 0);
                if (isString)
                {
                    if (!JSHelper2::ReadString(cx, icon, strVal))
                    {
                        JS_ReportErrorUTF8(cx, "icon string is invalid");
                        return false;
                    }

                    textSize = ImGui::CalcTextSize(strVal.c_str());
                }

                // compute render position (screen coords) inside the box so icon is centered
                float renderX = itemStartPos.x + (avail.x - (isString ? textSize.x : iconSize.x)) * 0.5f;
                float renderY = itemStartPos.y + ImGui::GetStyle().CellPadding.y + (iconSize.y * 0.1f);

                ImGui::SetCursorScreenPos(ImVec2(renderX, renderY));

                if (!RenderIcon(cx, icon, iconSize))
                {
                    return false;
                }

                // restore cursor so subsequent layout uses the reserved box region
                // ImGui::SetCursorScreenPos(prevScreenPos);
            }
            ImGui::PopFont();

            // move cursor to a position below the icon box and center the label
            // compute label width and place it centered within the available column width
            std::string lbl = data->Label;
            ImVec2 lblSize = ImGui::CalcTextSize(lbl.c_str());
            ImVec2 curScreen = ImGui::GetCursorScreenPos();
            float labelX = curScreen.x + (avail.x - lblSize.x) * 0.5f;
            float labelY = itemStartPos.y + (iconSize.y * 1.1f) + ImGui::GetStyle().ItemSpacing.y;
            ImGui::SetCursorScreenPos(ImVec2(labelX, labelY));
            ImGui::TextUnformatted(lbl.c_str());

            ImGui::EndGroup();
        }
        else if (mode == 1) // List
        {
            itemEndPos = itemStartPos + ImVec2(avail.x, std::numeric_limits<float>::max());
            // Render as a compact entry: icon (if present) then SameLine() then label.
            ImGui::BeginGroup();

            // Icon
            if (!data->Icon.isUndefined())
            {
                JS::RootedValue icon(cx, data->Icon);
                if (!RenderIcon(cx, icon, iconSize))
                {
                    return false;
                }
                ImGui::SameLine();
            }

            ImGui::TextUnformatted(data->Label.c_str());

            ImGui::EndGroup();
        }
        else // Details
        {
            ImGui::TableNextRow();
            // for each detail column, set column and render
            if (data->Details)
            {
                JS::RootedObject detailsObj(cx, data->Details);
                u32 len = 0;
                if (!JS::GetArrayLength(cx, detailsObj, &len))
                {
                    JS_ReportErrorUTF8(cx, "details must be an array");
                    return false;
                }
                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedValue dv(cx);
                    if (!JS_GetElement(cx, detailsObj, i, &dv))
                    {
                        JS_ReportErrorUTF8(cx, "failed to read detail element");
                        return false;
                    }
                    ImGui::TableSetColumnIndex(static_cast<int>(i));

                    // If this is the first column, render the icon first (if present)
                    if (i == 0 && !data->Icon.isUndefined())
                    {
                        JS::RootedValue icon(cx, data->Icon);
                        if (!RenderIcon(cx, icon, iconSize))
                        {
                            return false;
                        }
                        ImGui::SameLine();
                    }

                    if (dv.isString())
                    {
                        std::string s;
                        if (!JSHelper2::ReadString(cx, dv, s))
                        {
                            JS_ReportErrorUTF8(cx, "detail string is invalid");
                            return false;
                        }
                        ImGui::TextUnformatted(s.c_str());
                    }
                    else if (dv.isNumber())
                    {
                        ImGui::TextUnformatted(std::to_string(dv.toNumber()).c_str());
                    }
                    else
                    {
                        ImGui::TextUnformatted("");
                    }
                }
            }
            else
            {
                // no details: render label in first column (with icon if present)
                ImGui::TableSetColumnIndex(0);
                if (!data->Icon.isUndefined())
                {
                    JS::RootedValue icon(cx, data->Icon);

                    if (!RenderIcon(cx, icon, iconSize))
                    {
                        return false;
                    }
                    ImGui::SameLine();
                }
                ImGui::TextUnformatted(data->Label.c_str());
            }
        }


        // If this item has a drag source configured, offer a drag payload after rendering
        if (data->HasDragSource && data->DragEnabled)
        {
            // scope drag ID
            ImGui::PushID(data->DragId.c_str());
            if (ImGui::BeginDragDropSource((ImGuiDragDropFlags)data->DragFlags))
            {
                // Determine payload data: prefer OnDrag callback if provided, otherwise use stored payload string
                std::string payloadStr = data->DragPayloadData;
                if (data->DragOnDragCb)
                {
                    JS::RootedValue rval(cx);
                    JS::RootedValueArray<0> argv(cx);
                    if (!JSHelper2::CallFunction(cx, data->DragOnDragCb, argv, &rval))
                    {
                        ImGui::EndDragDropSource();
                        ImGui::PopID();
                        ImGui::PopID(); // pop the idData we pushed earlier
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

                const char* typeCStr = data->DragPayloadType.c_str();
                ImGui::SetDragDropPayload(typeCStr, static_cast<const void*>(payloadStr.c_str()), payloadStr.size());

                // Optional: render a minimal preview (use payload string as text)
                // If a dragChild object is provided, call its render() method to draw the preview.
                // Otherwise fall back to the simple payload string text preview.
                if (data->DragChild)
                {
                    ImGui::PushStyleVar(ImGuiStyleVar_CellPadding, ImVec2(4, 2));
                    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 4));
                    ImGui::AlignTextToFramePadding();
                    JS::RootedObject childObj(cx, data->DragChild);
                    JS::RootedValueArray<0> childArgs(cx);
                    JS::RootedValue childRval(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", childArgs, &childRval))
                    {
                        ImGui::EndDragDropSource();
                        ImGui::PopID();
                        ImGui::PopID(); // pop the idData we pushed earlier
                        return false;
                    }
                    ImGui::PopStyleVar(2);
                    ImGui::Dummy({0, 0});
                }
                else if (!payloadStr.empty())
                {
                    ImGui::TextUnformatted(payloadStr.c_str());
                }

                ImGui::EndDragDropSource();
            }
            ImGui::PopID();
        }

        // finished rendering into channel 1 - switch to channel 0 to draw background/rectangles
        splitter.SetCurrentChannel(drawList, 0);
        // draw a semi-transparent rectangle covering the item bounds if valid

        if (ImGui::IsMouseHoveringRect(itemStartPos, itemEndPos))
        {
            drawList->AddRectFilled(itemStartPos, itemEndPos, ImGui::GetColorU32(ImGuiCol_HeaderActive));
        }


        // merge channels back and finish
        splitter.Merge(drawList);

        // Right-click context menu: open popup while hovering this item
        if (data->ContextMenu)
        {
            // use a stable ID within the item's pushed ID stack
            constexpr const char* popupId = "context";

            if (ImGui::IsMouseHoveringRect(itemStartPos, itemEndPos) &&
                ImGui::IsMouseClicked(ImGuiMouseButton_Right))
            {
                ImGui::OpenPopup(popupId);
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
            if (ImGui::BeginPopup(popupId))
            {
                // ImGui::SetCursorScreenPos(ImGui::GetWindowPos());
                JS::RootedObject menuObj(cx, data->ContextMenu);
                JS::RootedValueArray<0> margv(cx);
                JS::RootedValue mrval(cx);
                if (!JSHelper2::CallMethod(cx, menuObj, "render", margv, &mrval))
                {
                    ImGui::EndPopup();
                    ImGui::PopStyleVar();
                    ImGui::PopID();
                    return false;
                }

                ImGui::EndPopup();
            }
            ImGui::PopStyleVar();
        }

        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && ImGui::IsMouseHoveringRect(itemStartPos, itemEndPos))
        {
            if (data->OnSelectCb)
            {
                JS::RootedValue rval(cx);
                JS::RootedValueArray<0> argv(cx);
                if (!JSHelper2::CallFunction(cx, data->OnSelectCb, argv, &rval))
                {
                    ImGui::PopID();
                    return false;
                }
            }
        }


        ImGui::PopID();
        return true;
    }

    void UIObjectListItem::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                             Methods, StaticProperties, StaticMethods)
        };
    }
}
