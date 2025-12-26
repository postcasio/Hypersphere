#pragma once

#include "../../../ThirdParty/ImGui.h"
#include "../../JSEngine.h"
#include "../../JSHelper2.h"
#include <string>

namespace HS::Script::Api::UI
{
    struct UIID
    {
        struct Data
        {
            std::string Value; // store the ID as a string
            ImGuiID GetID();
            string GetLabelWithID(const string_view& label);
            string GetLabelWithIDAndPostfix(const string_view& label, const string_view& postfix);
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(UIID)
        SCRIPT_DATA_METHODS(Data)

        static UIID* Create(JSContext* cx);
        static UIID* Create(JSContext* cx, JSObject* obj);
        // Accept only a string value (no backwards compatibility with ImGui IDs)
        static UIID* Create(JSContext* cx, const std::string& id);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static void Dispose();
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Access underlying ID as string
        static bool JSGetValue(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetValue(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("value", JSGetValue, JSSetValue, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
