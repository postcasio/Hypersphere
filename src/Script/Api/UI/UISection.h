// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/UI/UISection.h
#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"

namespace HS::Script::Api::UI
{
    struct UISection
    {
        struct Data
        {
            // No section-specific data
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UISection)
        SCRIPT_DATA_METHODS(Data)

        static UISection* Create(JSContext* cx);
        static UISection* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}

