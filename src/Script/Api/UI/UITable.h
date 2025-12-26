#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

#include <vector>
#include <string>
#include "../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    struct UITable
    {
        struct Column
        {
            ImGuiTableColumnFlags Flags = 0;
            std::string Heading;
            float Width = 0.0f; // optional initial width (passed to TableSetupColumn)
        };

        struct Data
        {
            ImGuiTableFlags Flags = 0;
            std::vector<Column> Columns;
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UITable)
        SCRIPT_DATA_METHODS(Data)

        static UITable* Create(JSContext* cx);
        static UITable* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods / Properties exposed to JS
        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
