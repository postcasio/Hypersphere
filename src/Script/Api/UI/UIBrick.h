// filepath: src/Script/Api/UI/UIBrick.h
#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"
#include "UIPopup.h"

#include <string>
#include <imgui.h>

namespace HS::Script::Api::UI
{
    struct UIBrick
    {
        enum class Flow
        {
            Row,
            Column
        };

        struct Data
        {
            JS::Heap<JSObject*> Left;
            JS::Heap<JSObject*> Popup{nullptr};
            std::string Id; // unique identifier for ImGui scoping
            float Width = 0.0f; // optional fixed width for the brick; 0 = auto
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIBrick)
        SCRIPT_DATA_METHODS(Data)

        static UIBrick* Create(JSContext* cx);
        static UIBrick* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetLeft(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLeft(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetPopup(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPopup(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods / Properties exposed to JS
        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("id", JSGetId, JSPROP_ENUMERATE),
            JS_PSGS("left", JSGetLeft, JSSetLeft, JSPROP_ENUMERATE),
            JS_PSGS("popup", JSGetPopup, JSSetPopup, JSPROP_ENUMERATE),
            JS_PSGS("width", JSGetWidth, JSSetWidth, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
