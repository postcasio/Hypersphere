#pragma once

#include "../../JSEngine.h"
#include "../../JSHelper2.h"
#include "../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    struct UIWindowClass
    {
        struct Data
        {
            // Store ImGuiWindowClass members individually so we can keep JS heap refs
            JS::Heap<JSObject*> ClassId{nullptr};
            JS::Heap<JSObject*> ParentViewportId{nullptr};
            JS::Heap<JSObject*> FocusRouteParentWindowId{nullptr};

            ImGuiViewportFlags ViewportFlagsOverrideSet{0};
            ImGuiViewportFlags ViewportFlagsOverrideClear{0};
            ImGuiTabItemFlags TabItemFlagsOverrideSet{0};
            ImGuiDockNodeFlags DockNodeFlagsOverrideSet{0};

            bool DockingAlwaysTabBar{false};
            bool DockingAllowUnclassed{true};

            // Construct an ImGuiWindowClass from the stored members. Requires a JSContext
            ImGuiWindowClass GetWindowClass() const;
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(UIWindowClass)
        SCRIPT_DATA_METHODS(Data)

        static UIWindowClass* Create(JSContext* cx);
        static UIWindowClass* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getters/Setters
        static bool JSGetClassId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetClassId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetParentViewportId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetParentViewportId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetFocusRouteParentWindowId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFocusRouteParentWindowId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetViewportFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetViewportFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetViewportFlagsOverrideClear(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetViewportFlagsOverrideClear(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetTabItemFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTabItemFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetDockNodeFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockNodeFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetDockingAlwaysTabBar(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockingAlwaysTabBar(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetDockingAllowUnclassed(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDockingAllowUnclassed(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("classId", JSGetClassId, JSSetClassId, JSPROP_ENUMERATE),
            JS_PSGS("parentViewportId", JSGetParentViewportId, JSSetParentViewportId, JSPROP_ENUMERATE),
            JS_PSGS("focusRouteParentWindowId", JSGetFocusRouteParentWindowId, JSSetFocusRouteParentWindowId, JSPROP_ENUMERATE),
            JS_PSGS("viewportFlagsOverrideSet", JSGetViewportFlagsOverrideSet, JSSetViewportFlagsOverrideSet, JSPROP_ENUMERATE),
            JS_PSGS("viewportFlagsOverrideClear", JSGetViewportFlagsOverrideClear, JSSetViewportFlagsOverrideClear, JSPROP_ENUMERATE),
            JS_PSGS("tabItemFlagsOverrideSet", JSGetTabItemFlagsOverrideSet, JSSetTabItemFlagsOverrideSet, JSPROP_ENUMERATE),
            JS_PSGS("dockNodeFlagsOverrideSet", JSGetDockNodeFlagsOverrideSet, JSSetDockNodeFlagsOverrideSet, JSPROP_ENUMERATE),
            JS_PSGS("dockingAlwaysTabBar", JSGetDockingAlwaysTabBar, JSSetDockingAlwaysTabBar, JSPROP_ENUMERATE),
            JS_PSGS("dockingAllowUnclassed", JSGetDockingAllowUnclassed, JSSetDockingAllowUnclassed, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
