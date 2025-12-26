#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UIDragSource : public UIContainer
    {
        struct Data
        {
            bool Enabled;
            std::string PayloadType;
            uint32_t Flags;
            std::string PayloadData;
            JS::Heap<JSObject*> OnDragCb;
            // optional dragChild object to use as drag preview
            JS::Heap<JSObject*> DragChild;
            std::string Id;

            Data() : Enabled(true), PayloadType(""), Flags(0), PayloadData(""), OnDragCb(nullptr), DragChild(nullptr), Id("") {}
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIDragSource)
        SCRIPT_DATA_METHODS(Data)

        static UIDragSource* Create(JSContext* cx);
        static UIDragSource* Create(JSContext* cx, JSObject* obj);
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

        static bool JSGetData(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetData(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOnDrag(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnDrag(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetDragChild(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetDragChild(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("enabled", JSGetEnabled, JSSetEnabled, JSPROP_ENUMERATE),
            JS_PSGS("payloadType", JSGetPayloadType, JSSetPayloadType, JSPROP_ENUMERATE),
            JS_PSGS("flags", JSGetFlags, JSSetFlags, JSPROP_ENUMERATE),
            JS_PSGS("data", JSGetData, JSSetData, JSPROP_ENUMERATE),
            JS_PSGS("onDrag", JSGetOnDrag, JSSetOnDrag, JSPROP_ENUMERATE),
            JS_PSGS("dragChild", JSGetDragChild, JSSetDragChild, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

