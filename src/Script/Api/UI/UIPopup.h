#pragma once

#include "UIContainer.h"
#include "../../JSEngine.h"
#include "UIID.h"
#include <js/RootingAPI.h>
#include <string>

namespace HS::Script::Api::UI
{
    struct UIPopup
    {
        struct Data : public UIContainer::Data
        {
            JS::Heap<JSObject*> Id{nullptr};
            bool IsOpen{false};
            bool OpenNextRender{false};
            bool Modal{false};
            std::string Title{""};
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UIPopup)
        SCRIPT_DATA_METHODS(Data)

        static UIPopup* Create(JSContext* cx);
        static UIPopup* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);

        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Property accessors
        static bool JSGetId(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetId(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetOpen(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOpen(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetModal(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetModal(JSContext* cx, u32 argc, JS::Value* vp);

        static bool JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSFuncOpen(JSContext* cx, u32 argc, JS::Value* vp);

        // Helpers
        static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::MutableHandleObject outId, std::string& outError);

        static constexpr JSPropertySpec Properties[] = {
            JS_PSGS("id", JSGetId, JSSetId, JSPROP_ENUMERATE),
            JS_PSGS("open", JSGetOpen, JSSetOpen, JSPROP_ENUMERATE),
            JS_PSGS("modal", JSGetModal, JSSetModal, JSPROP_ENUMERATE),
            JS_PSGS("title", JSGetTitle, JSSetTitle, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("render", JSFuncRender, 0, 0),
            JS_FS_END
        };

        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};

    };
}
