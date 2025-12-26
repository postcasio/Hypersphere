#include "UINodeEditor.h"
#include <js/Array.h>
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include "../UIMenu.h"
#include "../../Math/Vec2.h"
#include "../../Math/Vec4.h"


namespace HS::Script::Api::UI
{
    void UINodeEditor::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data)
        {
            if (data->EditorContext)
            {
                ImNodes::EditorContextFree(data->EditorContext);
                data->EditorContext = nullptr;
            }
            delete data;
        }

        UIContainer::Finalize(gcx, obj);
    }

    void UINodeEditor::Trace(JSTracer* trc, JSObject* obj)
    {
        // Trace the stored callback so GC keeps it alive
        auto* data = FromObject(obj)->GetData();
        if (data->OnLinkCreatedCb)
        {
            JS::TraceEdge(trc, &data->OnLinkCreatedCb, "UINodeEditor::OnLinkCreatedCb");
        }
        if (data->OnLinkDestroyedCb)
        {
            JS::TraceEdge(trc, &data->OnLinkDestroyedCb, "UINodeEditor::OnLinkDestroyedCb");
        }
        if (data->OnLinkStartedCb)
        {
            JS::TraceEdge(trc, &data->OnLinkStartedCb, "UINodeEditor::OnLinkStartedCb");
        }
        if (data->Links)
        {
            JS::TraceEdge(trc, &data->Links, "UINodeEditor::Links");
        }
        if (data->ContextMenu)
        {
            JS::TraceEdge(trc, &data->ContextMenu, "UINodeEditor::ContextMenu");
        }
        if (data->NewLinkColor)
        {
            JS::TraceEdge(trc, &data->NewLinkColor, "UINodeEditor::NewLinkColor");
        }

        UIContainer::Trace(trc, obj);
    }

    UINodeEditor* UINodeEditor::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UINodeEditor* UINodeEditor::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UINodeEditor::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        // default callback to null
        data->OnLinkCreatedCb = JS::Heap<JSObject*>{nullptr};
        // default onLinkDestroyed to null
        data->OnLinkDestroyedCb = JS::Heap<JSObject*>{nullptr};
        // default onLinkStarted to null
        data->OnLinkStartedCb = JS::Heap<JSObject*>{nullptr};
        // default links to empty array
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 0));
        data->Links = JS::Heap<JSObject*>{arr.get()};
        // default context menu to null
        data->ContextMenu = JS::Heap<JSObject*>{nullptr};
        // default new link color to null
        data->NewLinkColor = JS::Heap<JSObject*>{nullptr};
        data->LastRightClickPosition = ImVec2{0.0f, 0.0f};
        data->Id.clear();

        data->EditorContext = ImNodes::EditorContextCreate();

        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UINodeEditor::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UINodeEditor::Clasp, args))));

        // Accept optional `children` in options like other containers
        if (argc > 0 && args.get(0).isObject())
        {
            JS::RootedObject opts(cx, &args.get(0).toObject());

            // optional id
            if (!JSHelper2::ReadPropOptionalString(cx, opts, "id", FromObject(thisObj)->GetData()->Id))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: id must be a string");
                return false;
            }

            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: 'children' must be an Array if provided");
                return false;
            }

            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }

            // optional onLinkCreated callback
            JS::Heap<JSObject*> onLinkCreatedHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onLinkCreated", onLinkCreatedHeap))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: onLinkCreated must be a function");
                return false;
            }

            if (onLinkCreatedHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->OnLinkCreatedCb = JS::Heap<JSObject*>{onLinkCreatedHeap};
            }

            // optional onLinkDestroyed callback
            JS::Heap<JSObject*> onLinkDestroyedHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onLinkDestroyed", onLinkDestroyedHeap))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: onLinkDestroyed must be a function");
                return false;
            }

            if (onLinkDestroyedHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->OnLinkDestroyedCb = JS::Heap<JSObject*>{onLinkDestroyedHeap};
            }

            // optional onLinkStarted callback
            JS::Heap<JSObject*> onLinkStartedHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onLinkStarted", onLinkStartedHeap))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: onLinkStarted must be a function");
                return false;
            }

            if (onLinkStartedHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->OnLinkStartedCb = JS::Heap<JSObject*>{onLinkStartedHeap};
            }

            // optional links array: array of [startAttr, endAttr]
            JS::Heap<JSObject*> linksHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "links", linksHeap))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: links must be an Array if provided");
                return false;
            }
            if (linksHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->Links = JS::Heap<JSObject*>{linksHeap};
            }

            // optional contextMenu: UIMenu instance
            JS::RootedObject contextMenuObj(cx);
            if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "contextMenu", UIMenu::Proto, &contextMenuObj))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: contextMenu must be a UIMenu instance");
                return false;
            }

            if (contextMenuObj)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->ContextMenu = JS::Heap<JSObject*>{contextMenuObj};
            }

            // optional newLinkColor: Vec4 instance
            JS::RootedObject newLinkColorObj(cx);
            if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "newLinkColor", Vec4::Proto, &newLinkColorObj))
            {
                JS_ReportErrorUTF8(cx, "UINodeEditor: newLinkColor must be a Vec4 instance");
                return false;
            }
            if (newLinkColorObj)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->NewLinkColor = JS::Heap<JSObject*>{newLinkColorObj};
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UINodeEditor::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINodeEditor this object");
            return false;
        }

        const auto* data = FromObject(thisObj)->GetData();
        JS::RootedString s(cx, JS_NewStringCopyZ(cx, data->Id.c_str()));
        if (!s) return false;
        args.rval().setString(s);
        return true;
    }

    bool UINodeEditor::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINodeEditor this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (argc < 1 || args.get(0).isNullOrUndefined())
        {
            data->Id.clear();
            args.rval().setUndefined();
            return true;
        }

        std::string id;
        if (!JSHelper2::ReadArgString(cx, args, 0, id))
        {
            JS_ReportErrorUTF8(cx, "UINodeEditor.id must be a string");
            return false;
        }

        data->Id = std::move(id);

        args.rval().setUndefined();
        return true;
    }

    bool UINodeEditor::JSGetLinks(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->Links)
        {
            args.rval().setObject(*data->Links);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UINodeEditor::JSSetLinks(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject v(cx);
        if (!JSHelper2::ReadArgArray(cx, args, 0, &v))
        {
            JS_ReportErrorUTF8(cx, "links must be an Array");
            return false;
        }

        data->Links = JS::Heap<JSObject*>{v};

        args.rval().setUndefined();
        return true;
    }

    bool UINodeEditor::JSGetOnLinkCreated(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnLinkCreatedCb)
        {
            args.rval().setObject(*data->OnLinkCreatedCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UINodeEditor::JSSetOnLinkCreated(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnLinkCreatedCb))
        {
            JS_ReportErrorUTF8(cx, "onLinkCreated must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UINodeEditor::JSGetOnLinkDestroyed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnLinkDestroyedCb)
        {
            args.rval().setObject(*data->OnLinkDestroyedCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UINodeEditor::JSSetOnLinkDestroyed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnLinkDestroyedCb))
        {
            JS_ReportErrorUTF8(cx, "onLinkDestroyed must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UINodeEditor::JSGetOnLinkStarted(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->OnLinkStartedCb)
        {
            args.rval().setObject(*data->OnLinkStartedCb);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UINodeEditor::JSSetOnLinkStarted(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnLinkStartedCb))
        {
            JS_ReportErrorUTF8(cx, "onLinkStarted must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UINodeEditor::JSGetNewLinkColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->NewLinkColor)
        {
            args.rval().setObject(*data->NewLinkColor);
        }
        else
        {
            args.rval().setUndefined();
        }

        return true;
    }

    bool UINodeEditor::JSSetNewLinkColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject newColorObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, Vec4::Proto, &newColorObj))
        {
            JS_ReportErrorUTF8(cx, "newLinkColor must be a Vec4");
            return false;
        }

        if (newColorObj)
        {
            data->NewLinkColor = JS::Heap<JSObject*>{newColorObj};
        }
        else
        {
            data->NewLinkColor = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    // Getter for last right-click position (read-only)
    bool UINodeEditor::JSGetLastRightClickPosition(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINodeEditor this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // Convert ImVec2 to vec2 and wrap in a Vec2 script object
        vec2 v{data->LastRightClickPosition.x, data->LastRightClickPosition.y};
        auto* wrap = Vec2::Create(cx, v);
        if (!wrap)
        {
            JS_ReportErrorUTF8(cx, "Failed to create Vec2 object");
            return false;
        }

        JS::RootedObject robj(cx, Vec2::AsObject(wrap));
        args.rval().setObject(*robj);
        return true;
    }

    bool UINodeEditor::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINodeEditor this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!data->Id.empty())
        {
            ImGui::PushID(data->Id.c_str());
        }

        if (data->EditorContext)
        {
            ImNodes::EditorContextSet(data->EditorContext);
        }

        // Begin ImNodes node editor scope
        ImNodes::PushStyleVar(ImNodesStyleVar_PinCircleRadius, 4.0f);
        ImNodes::PushStyleVar(ImNodesStyleVar_PinLineThickness, 3.0f);
        ImNodes::PushStyleVar(ImNodesStyleVar_PinOffset, -10.0f);
        ImNodes::PushStyleVar(ImNodesStyleVar_NodePadding, ImVec2(20, 8));
        ImNodes::BeginNodeEditor();

        JS::RootedValueArray<0> superArgs(cx);
        JS::RootedValue rval(cx);

        if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", superArgs, &rval))
        {
            ImNodes::EndNodeEditor();
            ImNodes::PopStyleVar(3);
            if (!data->Id.empty())
            {
                ImGui::PopID();
            }
            args.rval().setUndefined();
            return false;
        }

        // If Links array is set, iterate and call ImNodes::Link for each [first, second]
        if (data->Links)
        {
            JS::RootedObject linksObj(cx, data->Links);
            u32 linksLen = 0;
            if (JS::GetArrayLength(cx, linksObj, &linksLen))
            {
                for (u32 i = 0; i < linksLen; ++i)
                {
                    JS::RootedValue item(cx);
                    if (!JS_GetElement(cx, linksObj, i, &item)) continue;
                    if (!item.isObject()) continue;

                    JS::RootedObject pairObj(cx, &item.toObject());
                    bool isArr = false;
                    if (!JS::IsArrayObject(cx, pairObj, &isArr) || !isArr) continue;

                    u32 pairLen = 0;
                    if (!JS::GetArrayLength(cx, pairObj, &pairLen) || pairLen < 2) continue;

                    JS::RootedValue firstV(cx);
                    JS::RootedValue secondV(cx);
                    if (!JS_GetElement(cx, pairObj, 0, &firstV)) continue;
                    if (!JS_GetElement(cx, pairObj, 1, &secondV)) continue;

                    i32 first = 0, second = 0;
                    if (!JSHelper2::ReadInt32(cx, firstV, first)) continue;
                    if (!JSHelper2::ReadInt32(cx, secondV, second)) continue;

                    // Optional third element: Vec4 color for the link
                    bool pushedLinkColor = false;
                    vec4 colorVal{0.0f, 0.0f, 0.0f, 0.0f};
                    if (pairLen >= 3)
                    {
                        JS::RootedValue thirdV(cx);
                        if (JS_GetElement(cx, pairObj, 2, &thirdV))
                        {
                            // Try to read a Vec4 from the third element. If successful, push the ImNodes link color style.
                            if (JSHelper2::ReadVec4(cx, thirdV, colorVal))
                            {
                                ImNodes::PushColorStyle(ImNodesCol_Link, ImColor(colorVal.x, colorVal.y, colorVal.z, colorVal.w));
                                ImNodes::PushColorStyle(ImNodesCol_LinkHovered, ImColor(colorVal.x, colorVal.y, colorVal.z, colorVal.w));
                                ImNodes::PushColorStyle(ImNodesCol_LinkSelected, ImColor(colorVal.x, colorVal.y, colorVal.z, colorVal.w));
                                pushedLinkColor = true;
                            }
                        }
                    }

                    // Call ImNodes::Link with index i as the link id
                    ImNodes::Link(static_cast<int>(i), first, second);

                    if (pushedLinkColor)
                    {
                        ImNodes::PopColorStyle();
                        ImNodes::PopColorStyle();
                        ImNodes::PopColorStyle();
                    }
                }
            }
        }

        ImNodes::MiniMap();

        // If a NewLinkColor is set, push it before ending the editor so the color applies to the new link being created
        bool pushedNewLinkColor = false;
        vec4 newLinkColorVal{0.0f, 0.0f, 0.0f, 0.0f};
        if (data->NewLinkColor)
        {
            // Try to read the Vec4 value from the stored Vec4 wrapper
            JS::RootedObject newColorObj(cx, data->NewLinkColor);
            if (JSHelper2::ReadVec4(cx, newColorObj, newLinkColorVal))
            {
                ImNodes::PushColorStyle(ImNodesCol_Link, ImColor(newLinkColorVal.x, newLinkColorVal.y, newLinkColorVal.z, newLinkColorVal.w));
                pushedNewLinkColor = true;
            }
        }
        // Right-click context menu: open popup at editor-local position
        if (data->ContextMenu)
        {
            const auto editorHovered = ImNodes::IsEditorHovered();
            if (ImGui::IsMouseClicked(ImGuiMouseButton_Right) && editorHovered)
            {
                const auto mousePos = ImGui::GetMousePos();
                const auto windowPos = ImGui::GetWindowPos();
                ImVec2 panning = ImNodes::GetCurrentContext()->EditorCtx->Panning;

                data->LastRightClickPosition = ImVec2{mousePos.x - windowPos.x - panning.x, mousePos.y - windowPos.y - panning.y};

                ImGui::OpenPopup("context");
            }

            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
            if (ImGui::BeginPopup("context"))
            {
                ImGui::SetCursorScreenPos(ImGui::GetWindowPos());

                // Call the contextMenu's render method
                JS::RootedObject menuObj(cx, data->ContextMenu);
                JS::RootedValueArray<0> margv(cx);
                JS::RootedValue mrval(cx);
                if (!JSHelper2::CallMethod(cx, menuObj, "render", margv, &mrval))
                {
                    ImGui::EndPopup();
                    ImGui::PopStyleVar();
                    ImNodes::EndNodeEditor();
                    ImNodes::PopStyleVar(3);
                    if (!data->Id.empty())
                    {
                        ImGui::PopID();
                    }
                    return false;
                }

                ImGui::EndPopup();
            }
            ImGui::PopStyleVar();
        }

        ImNodes::EndNodeEditor();
        ImNodes::PopStyleVar(3);

        if (pushedNewLinkColor)
        {
            ImNodes::PopColorStyle();
        }

        // After rendering, check if a new link was created
        int startAttr = 0, endAttr = 0;
        if (ImNodes::IsLinkCreated(&startAttr, &endAttr))
        {
            if (data->OnLinkCreatedCb)
            {
                JS::RootedValueArray<2> argv(cx);
                argv[0].setInt32(startAttr);
                argv[1].setInt32(endAttr);
                JS::RootedValue cbRval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnLinkCreatedCb, argv, &cbRval))
                {
                    return false;
                }
            }
        }

        // Check if a link drag was started and call optional onLinkStarted with the start attribute
        int startedAttr = -1;
        if (ImNodes::IsLinkStarted(&startedAttr))
        {
            if (data->OnLinkStartedCb)
            {
                JS::RootedValueArray<1> sargv(cx);
                sargv[0].setInt32(startedAttr);
                JS::RootedValue scbRval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnLinkStartedCb, sargv, &scbRval))
                {
                    return false;
                }
            }
        }

        // Check if a link was destroyed and call the optional callback with the link id
        int destroyedLinkId = -1;
        if (ImNodes::IsLinkDestroyed(&destroyedLinkId))
        {
            if (data->OnLinkDestroyedCb)
            {
                JS::RootedValueArray<1> dargv(cx);
                dargv[0].setInt32(destroyedLinkId);
                JS::RootedValue dcbRval(cx);

                if (!JSHelper2::CallFunction(cx, data->OnLinkDestroyedCb, dargv, &dcbRval))
                {
                    return false;
                }
            }
        }


        if (!data->Id.empty())
        {
            ImGui::PopID();
        }

        args.rval().setUndefined();
        return true;
    }

    void UINodeEditor::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};

        // Expose ImNodes pin shape enum as a plain JS object `UIPinShape` with numeric values
        JS::RootedObject pinShape(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, pinShape, "Circle", static_cast<u32>(ImNodesPinShape_Circle));
        JSHelper2::SetPropertyUint32(cx, pinShape, "CircleFilled", static_cast<u32>(ImNodesPinShape_CircleFilled));
        JSHelper2::SetPropertyUint32(cx, pinShape, "Triangle", static_cast<u32>(ImNodesPinShape_Triangle));
        JSHelper2::SetPropertyUint32(cx, pinShape, "TriangleFilled", static_cast<u32>(ImNodesPinShape_TriangleFilled));
        JSHelper2::SetPropertyUint32(cx, pinShape, "Quad", static_cast<u32>(ImNodesPinShape_Quad));
        JSHelper2::SetPropertyUint32(cx, pinShape, "QuadFilled", static_cast<u32>(ImNodesPinShape_QuadFilled));
        JS::RootedValue pinShapeVal(cx, JS::ObjectValue(*pinShape));
        JS_SetProperty(cx, global, "UIPinShape", pinShapeVal);
    }
}
