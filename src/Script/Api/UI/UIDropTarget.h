#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIDropTarget : public UIContainer
    {
        struct Data
        {
            bool Enabled;
            std::string PayloadType;
            uint32_t Flags;
            JS::Heap<JSObject*> OnDropCb;
            std::string Id;

            Data() : Enabled(true), PayloadType(""), Flags(0), OnDropCb(nullptr), Id("") {}
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIDropTarget)
        SCRIPT_DATA_METHODS(Data)

        static UIDropTarget* Create(JSContext* cx);
        static UIDropTarget* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetEnabled(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetEnabled(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetPayloadType(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPayloadType(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnDrop(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnDrop(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("enabled", JSGetEnabled, JSSetEnabled, JSPROP_ENUMERATE),
            JS_PSGS("payloadType", JSGetPayloadType, JSSetPayloadType, JSPROP_ENUMERATE),
            JS_PSGS("flags", JSGetFlags, JSSetFlags, JSPROP_ENUMERATE),
            JS_PSGS("onDrop", JSGetOnDrop, JSSetOnDrop, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
