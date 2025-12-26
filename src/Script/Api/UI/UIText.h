#pragma once

#include "UIWidget.h"
#include "../../JSEngine.h"
#include "../../JSHelper.h"
#include <string>

namespace HS::Script::Api::UI
{
    struct UIText
    {
        struct Data
        {
            // Store displayed text
            std::string Text = "";
            // Store the JS Vec4 object for color (nullable)
            JS::Heap<JSObject*> ColorObj{nullptr};
            // If true, call ImGui::AlignTextToFramePadding() before rendering
            bool AlignToFrame = false;
            // If > 0, temporarily push a font size when rendering (ImGui::PushFont(nullptr, size))
            float FontSize = 0.0f;
        };

        enum Slots { DataSlot = UIWidget::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIText)
        SCRIPT_DATA_METHODS(Data)

        static UIText* Create(JSContext* cx);
        static UIText* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for text
        static bool JSGetText(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetText(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for color (Vec4 instance)
        static bool JSGetColor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetColor(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for alignToFrame (boolean)
        static bool JSGetAlignToFrame(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetAlignToFrame(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors for fontSize (float)
        static bool JSGetFontSize(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFontSize(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("text", JSGetText, JSSetText, JSPROP_ENUMERATE),
            JS_PSGS("color", JSGetColor, JSSetColor, JSPROP_ENUMERATE),
            JS_PSGS("alignToFrame", JSGetAlignToFrame, JSSetAlignToFrame, JSPROP_ENUMERATE),
            JS_PSGS("fontSize", JSGetFontSize, JSSetFontSize, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

