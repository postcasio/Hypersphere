#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"
#include <string>
#include "../../../ThirdParty/ImGui.h"
#include "../../../HS.h"

namespace HS::Script::Api::UI
{
    struct UIWindow
    {
        struct Data
        {
            std::string Title = "Window";
            JS::Heap<JSObject*> WindowClass{nullptr};
            JS::Heap<JSObject*> Id{nullptr};
            bool IsOpen = true;
            bool IsCollapsed = false;
            bool FullScreen = false;
            bool AlwaysOpen = false;
            ImGuiWindowFlags Flags = ImGuiWindowFlags_None;

            bool DockSpace = false;
            JS::Heap<JSObject*> DockSpaceWindowClass{nullptr};
            JS::Heap<JSObject*> DockSpaceId{nullptr};
            ImGuiDockNodeFlags DockSpaceFlags = ImGuiDockNodeFlags_None;

            uvec2 Extent{0u, 0u};

            // New: when true, the window will be rendered with zero internal ImGui window padding
            bool NoPadding = false;

            // New: optional MenuBar wrapper
            JS::Heap<JSObject*> MenuBar{nullptr};

            // New: request to bring this window to front on next render
            bool BringToFrontRequested = false;
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIWindow)
        SCRIPT_DATA_METHODS(Data)

        static UIWindow* Create(JSContext* cx);
        static UIWindow* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncBringToFront(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for title
        static bool JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for fullScreen
        static bool JSGetFullScreen(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFullScreen(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for ImGui window flags
        static bool JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for windowClass
        static bool JSGetWindowClass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWindowClass(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for id
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for alwaysOpen
        static bool JSGetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for isOpen and isCollapsed
        static bool JSGetCollapsed(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOpen(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOpen(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for dock space
        static bool JSGetDockSpace(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockSpace(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for dock space window class
        static bool JSGetDockSpaceWindowClass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockSpaceWindowClass(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for dock space id
        static bool JSGetDockSpaceId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockSpaceId(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for dock space flags
        static bool JSGetDockSpaceFlags(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockSpaceFlags(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessor for extent (read-only)
        static bool JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for noPadding
        static bool JSGetNoPadding(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetNoPadding(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for menuBar
        static bool JSGetMenuBar(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetMenuBar(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FN("bringToFront", JSFuncBringToFront, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("title", JSGetTitle, JSSetTitle, JSPROP_ENUMERATE),
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("windowClass", JSGetWindowClass, JSSetWindowClass, JSPROP_ENUMERATE),
            JS_PSGS("dockSpace", JSGetDockSpace, JSSetDockSpace, JSPROP_ENUMERATE),
            JS_PSGS("dockSpaceWindowClass", JSGetDockSpaceWindowClass, JSSetDockSpaceWindowClass, JSPROP_ENUMERATE),
            JS_PSGS("dockSpaceId", JSGetDockSpaceId, JSSetDockSpaceId, JSPROP_ENUMERATE),
            JS_PSGS("dockSpaceFlags", JSGetDockSpaceFlags, JSSetDockSpaceFlags, JSPROP_ENUMERATE),
            JS_PSGS("flags", JSGetFlags, JSSetFlags, JSPROP_ENUMERATE),
            JS_PSGS("alwaysOpen", JSGetAlwaysOpen, JSSetAlwaysOpen, JSPROP_ENUMERATE),
            JS_PSGS("noPadding", JSGetNoPadding, JSSetNoPadding, JSPROP_ENUMERATE),
            JS_PSGS("menuBar", JSGetMenuBar, JSSetMenuBar, JSPROP_ENUMERATE),
            JS_PSG("collapsed", JSGetCollapsed, JSPROP_ENUMERATE),
            JS_PSGS("open", JSGetOpen, JSSetOpen, JSPROP_ENUMERATE),
            JS_PSG("extent", JSGetExtent, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
