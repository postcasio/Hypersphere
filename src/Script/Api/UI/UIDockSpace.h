#pragma once

#include "UIWidget.h"
#include "../../JSEngine.h"
#include <string>
#include "../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    struct UIDockSpace
    {
        struct Data
        {
            JS::Heap<JSObject*> WindowClass{nullptr};
            JS::Heap<JSObject*> Id{nullptr};
            ImGuiDockNodeFlags Flags = ImGuiDockNodeFlags_None;
            bool FirstRender = true;
            ImGuiID DockSpaceId;
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIDockSpace)
        SCRIPT_DATA_METHODS(Data)

        static UIDockSpace* Create(JSContext* cx);
        static UIDockSpace* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static void SetupDockSpace(ImGuiID dockSpaceId);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for windowClass
        static bool JSGetWindowClass(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWindowClass(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for id
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for dock node flags
        static bool JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("windowClass", JSGetWindowClass, JSSetWindowClass, JSPROP_ENUMERATE),
            JS_PSGS("flags", JSGetFlags, JSSetFlags, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
