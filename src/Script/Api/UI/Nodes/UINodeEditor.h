#pragma once

#include "../../../JSEngine.h"
#include "../UIContainer.h"
#include "../../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    struct UINodeEditor
    {
        struct Data
        {
            // future ImNodes options can go here
            Data() = default;

            // optional id used to scope ImGui IDs
            std::string Id{};

            // optional callback invoked when a link is created: function(startAttr: number, endAttr: number)
            JS::Heap<JSObject*> OnLinkCreatedCb{nullptr};

            // optional callback invoked when a link is destroyed: function(linkId: number)
            JS::Heap<JSObject*> OnLinkDestroyedCb{nullptr};

            // optional callback invoked when a link drag is started: function(startAttr: number)
            JS::Heap<JSObject*> OnLinkStartedCb{nullptr};

            // optional JS array of links: each element is an array [startAttr, endAttr]
            JS::Heap<JSObject*> Links{nullptr};

            // optional context menu (UIMenu instance) shown on right-click
            JS::Heap<JSObject*> ContextMenu{nullptr};

            // optional Vec4 instance to use as the color for a new link being created
            JS::Heap<JSObject*> NewLinkColor{nullptr};

            // last right-click position in editor-local coordinates
            ImVec2 LastRightClickPosition{0.0f, 0.0f};

            // Per-node-editor ImNodes context (created via ImNodes::EditorContextCreate)
            ImNodesEditorContext* EditorContext{nullptr};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UINodeEditor)
        SCRIPT_DATA_METHODS(Data)

        static UINodeEditor* Create(JSContext* cx);
        static UINodeEditor* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // id property
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for links
        static bool JSGetLinks(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLinks(JSContext* cx, u32 argc, JS::Value* vp);

        // Callbacks and options
        static bool JSGetOnLinkCreated(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnLinkCreated(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnLinkDestroyed(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnLinkDestroyed(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnLinkStarted(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnLinkStarted(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetNewLinkColor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetNewLinkColor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getter for last right-click position (read-only)
        static bool JSGetLastRightClickPosition(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FN("render", JSFuncRender, 0, 0), JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("links", JSGetLinks, JSSetLinks, JSPROP_ENUMERATE),
            JS_PSGS("onLinkCreated", JSGetOnLinkCreated, JSSetOnLinkCreated, JSPROP_ENUMERATE),
            JS_PSGS("onLinkDestroyed", JSGetOnLinkDestroyed, JSSetOnLinkDestroyed, JSPROP_ENUMERATE),
            JS_PSGS("onLinkStarted", JSGetOnLinkStarted, JSSetOnLinkStarted, JSPROP_ENUMERATE),
            JS_PSGS("newLinkColor", JSGetNewLinkColor, JSSetNewLinkColor, JSPROP_ENUMERATE),
            JS_PSG("lastRightClickPosition", JSGetLastRightClickPosition, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
