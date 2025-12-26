#include "UINode.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include <js/Array.h>
#include <vector>
#include "../../../JSHelper2.h"
#include <imnodes.h>
#include <imgui.h>
#include "../../../../ThirdParty/IconsMaterialDesign.h"
#include "../../Math/Vec2.h"

namespace HS::Script::Api::UI
{
    void UINode::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UINode::Trace(JSTracer* trc, JSObject* obj)
    {
        // Trace the optional OnClose callback so GC keeps it alive
        auto* data = FromObject(obj)->GetData();
        if (data->OnCloseCb)
        {
            JS::TraceEdge(trc, &data->OnCloseCb, "UINode::OnCloseCb");
        }

        UIContainer::Trace(trc, obj);
    }

    UINode* UINode::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UINode* UINode::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UINode::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        // default onClose to null
        data->OnCloseCb = JS::Heap<JSObject*>{nullptr};
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UINode::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UINode::Clasp, args))));

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            if (!v.isObject())
            {
                JS_ReportErrorUTF8(cx, "UINode: options must be an object");
                return false;
            }

            JS::RootedObject opts(cx, &v.toObject());

            // required integer id
            i32 id = 0;
            if (!JSHelper2::ReadPropInt32(cx, opts, "id", id))
            {
                JS_ReportErrorUTF8(cx, "UINode: 'id' is required and must be an integer");
                return false;
            }

            // optional title
            std::string title;
            if (!JSHelper2::ReadPropOptionalString(cx, opts, "title", title))
            {
                // if property absent or unreadable, ensure title is empty
                title.clear();
            }

            // optional children
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UINode: 'children' must be an Array if provided");
                return false;
            }
            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }

            // optional onClose callback
            JS::Heap<JSObject*> onCloseHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalFunction(cx, opts, "onClose", onCloseHeap))
            {
                JS_ReportErrorUTF8(cx, "UINode: onClose must be a function");
                return false;
            }
            if (onCloseHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->OnCloseCb = JS::Heap<JSObject*>{onCloseHeap};
            }

            // optional alwaysOpen boolean
            bool tmpAlways = false;
            if (JSHelper2::ReadPropOptionalBool(cx, opts, "alwaysOpen", tmpAlways))
            {
                auto* data = FromObject(thisObj)->GetData();
                data->AlwaysOpen = tmpAlways;
            }

            auto* data = FromObject(thisObj)->GetData();
            data->Id = id;
            data->Title = std::move(title);
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UINode: options object is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    // Property getters/setters
    bool UINode::JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setString(JSHelper2::CreateString(cx, data->Title));
        return true;
    }

    bool UINode::JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Title))
        {
            JS_ReportErrorUTF8(cx, "title must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UINode::JSGetOnClose(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (data->OnCloseCb)
        {
            args.rval().setObject(*data->OnCloseCb);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UINode::JSSetOnClose(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnCloseCb))
        {
            JS_ReportErrorUTF8(cx, "onClose must be a function");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // alwaysOpen property
    bool UINode::JSGetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->AlwaysOpen);
        return true;
    }

    bool UINode::JSSetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->AlwaysOpen))
        {
            JS_ReportErrorUTF8(cx, "alwaysOpen must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // position property getter
    bool UINode::JSGetPosition(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // Convert ImVec2 native position to a Vec2 script object
        vec2 v{data->Position.x, data->Position.y};
        auto* wrap = Api::Vec2::Create(cx, v);
        if (!wrap)
        {
            JS_ReportErrorUTF8(cx, "Failed to create Vec2 object");
            return false;
        }

        JS::RootedObject robj(cx, Api::Vec2::AsObject(wrap));
        args.rval().setObject(*robj);
        return true;
    }

    // position property setter
    bool UINode::JSSetPosition(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        vec2 v;
        if (!JSHelper2::ReadArgVec2(cx, args, 0, v))
        {
            JS_ReportErrorUTF8(cx, "position must be a Vec2");
            return false;
        }

        data->Position = ImVec2(v.x, v.y);
        data->ShouldUpdatePosition = true;

        args.rval().setUndefined();
        return true;
    }

    bool UINode::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UINode this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // If requested, update ImNodes node position in grid space before beginning the node
        if (data->ShouldUpdatePosition)
        {
            ImNodes::SetNodeGridSpacePos(data->Id, data->Position);
            data->ShouldUpdatePosition = false;
        }

        ImNodes::BeginNode(data->Id);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 6));
        if (!data->Title.empty())
        {
            ImNodes::BeginNodeTitleBar();
            // Render title and a small close button at the right side of the title bar

            // ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4, 0));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(1, 2));
            ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImNodes::GetStyle().Colors[ImNodesCol_TitleBarHovered]);
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImNodes::GetStyle().Colors[ImNodesCol_TitleBarSelected]);

            bool closeClicked = false;
            if (!data->AlwaysOpen)
            {
                closeClicked = ImGui::Button(reinterpret_cast<const char*>(ICON_MD_CLOSE), ImVec2(20, 20));
                ImGui::SameLine();
            }
            ImGui::TextUnformatted(data->Title.c_str());
            ImGui::PopStyleColor(3);
            ImGui::PopStyleVar(2);
            ImNodes::EndNodeTitleBar();

            if (closeClicked && data->OnCloseCb)
            {
                // Call the JS callback with no arguments
                JS::RootedValueArray<0> argv(cx);
                JS::RootedValue cbRval(cx);
                if (!JSHelper2::CallFunction(cx, data->OnCloseCb, argv, &cbRval))
                {
                    // If the callback failed, propagate error
                    ImGui::PopStyleVar();
                    ImNodes::EndNode();
                    args.rval().setUndefined();
                    return false;
                }
            }
        }

        // Inline UIContainer::JSFuncRender but make a shallow copy of the children array first
        {
            auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
            JS::RootedObject childrenObj(cx, cdata->Children);

            if (childrenObj)
            {
                u32 len = 0;
                if (!JS::GetArrayLength(cx, childrenObj, &len))
                {
                    ImGui::PopStyleVar();
                    ImNodes::EndNode();
                    args.rval().setUndefined();
                    return false;
                }

                // Create a native vector and copy elements (shallow copy of JS values)
                std::vector<JS::Heap<JS::Value>> tempVec;
                tempVec.reserve(len);

                for (u32 i = 0; i < len; ++i)
                {
                    JS::RootedValue elem(cx);
                    if (!JS_GetElement(cx, childrenObj, i, &elem))
                    {
                        tempVec.emplace_back(JS::UndefinedValue());
                    }
                    else
                    {
                        tempVec.emplace_back(elem);
                    }
                }

                // Iterate the native vector so modifications to the original children don't affect us
                for (u32 i = 0; i < tempVec.size(); ++i)
                {
                    JS::Heap<JS::Value>& hv = tempVec[i];
                    JS::RootedValue elem(cx, hv);
                    if (!elem.isObject()) continue;

                    JS::RootedObject childObj(cx, &elem.toObject());

                    JS::RootedValue rval(cx);
                    JS::RootedValueArray<0> argv(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        ImGui::PopStyleVar();
                        ImNodes::EndNode();
                        args.rval().setUndefined();
                        return false;
                    }
                }
            }
        }

        ImGui::Dummy({0, 0});
        ImGui::PopStyleVar();
        ImNodes::EndNode();

        data->Position = ImNodes::GetNodeGridSpacePos(data->Id);

        args.rval().setUndefined();
        return true;
    }

    void UINode::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                  StaticProperties, StaticMethods)};
    }
}
