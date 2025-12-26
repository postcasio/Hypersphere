#pragma once

#include "UIWidget.h"
#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include "../Render/ImGUITexture.h"
#include "../Math/UVec2.h"
#include "../../../ThirdParty/ImGui.h"

namespace HS::Script::Api::UI
{
    struct UITexture
    {
        struct Data
        {
            JS::Heap<JSObject*> Texture{nullptr};
            JS::Heap<JSObject*> ExtentObj{nullptr};
            float Rounding{0.0f};
            bool Border{false};
            std::string Label{};
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UITexture)
        SCRIPT_DATA_METHODS(Data)

        static UITexture* Create(JSContext* cx);
        static UITexture* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Properties
        static bool JSGetTexture(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTexture(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetExtent(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetRounding(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetRounding(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetBorder(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetBorder(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("texture", JSGetTexture, JSSetTexture, JSPROP_ENUMERATE),
            JS_PSGS("extent", JSGetExtent, JSSetExtent, JSPROP_ENUMERATE),
            JS_PSGS("rounding", JSGetRounding, JSSetRounding, JSPROP_ENUMERATE),
            JS_PSGS("border", JSGetBorder, JSSetBorder, JSPROP_ENUMERATE),
            JS_PSGS("label", JSGetLabel, JSSetLabel, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

