#pragma once

#include "UINode.h"
#include "../UIContainer.h"
#include "../../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIAttribute
    {
        struct Data
        {
            i32 Id;
            std::string Title;
            u32 IOType; // 0 = Input, 1 = Output, 2 = St
            // Optional pin color stored as a JS Vec4 object (nullable)
            JS::Heap<JSObject*> PinColorObj{nullptr};
            // Optional pin shape (matches UIPinShape / ImNodesPinShape). Default 0 (Circle).
            u32 PinShape{0};

            Data() : Id(0), Title(), IOType(0), PinColorObj(nullptr), PinShape(0) {}
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIAttribute)
        SCRIPT_DATA_METHODS(Data)

        static UIAttribute* Create(JSContext* cx);
        static UIAttribute* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Getter/setter for optional pin color (Vec4)
        static bool JSGetPinColor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPinColor(JSContext* cx, u32 argc, JS::Value* vp);

        // Getter/setter for pin shape (enum UIPinShape / ImNodesPinShape)
        static bool JSGetPinShape(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPinShape(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FN("render", JSFuncRender, 0, 0), JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("pinColor", JSGetPinColor, JSSetPinColor, JSPROP_ENUMERATE),
            JS_PSGS("pinShape", JSGetPinShape, JSSetPinShape, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
