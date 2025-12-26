#pragma once

#include "../../../JSEngine.h"
#include "../UIContainer.h"
#include <imgui.h>
#include <string>

namespace HS::Script::Api::UI
{
    struct UINode
    {
        struct Data
        {
            i32 Id;
            std::string Title;

            // Position to set in ImNodes grid space and a flag to request updating it
            ImVec2 Position;
            bool ShouldUpdatePosition;

            // optional close callback
            JS::Heap<JSObject*> OnCloseCb{nullptr};

            // when true, do not render the close button
            bool AlwaysOpen = false;

            Data() : Id(0), Title(), Position{0.0f, 0.0f}, ShouldUpdatePosition(false) {}
        };

        enum Slots { DataSlot = UIContainer::Slots::SlotCount, SlotCount };

        SCRIPT_OBJECT(UINode)
        SCRIPT_DATA_METHODS(Data)

        static UINode* Create(JSContext* cx);
        static UINode* Create(JSContext* cx, JSObject* obj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);

        static void Initialize(JSContext* cx, const JS::RootedObject& global);


        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Property getters/setters
        static bool JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp);

        // onClose property
        static bool JSGetOnClose(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetOnClose(JSContext* cx, u32 argc, JS::Value* vp);

        // alwaysOpen property
        static bool JSGetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp);

        // position property (replaces setPosition method)
        static bool JSGetPosition(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSSetPosition(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
         static bool JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp);

         static constexpr JSFunctionSpec Methods[] = {
             JS_FN("render", JSFuncRender, 0, 0),
             JS_FS_END};
         static constexpr JSPropertySpec Properties[] = {
             JS_PSGS("title", JSGetTitle, JSSetTitle, JSPROP_ENUMERATE),
             JS_PSGS("onClose", JSGetOnClose, JSSetOnClose, JSPROP_ENUMERATE),
             JS_PSGS("position", JSGetPosition, JSSetPosition, JSPROP_ENUMERATE),
             JS_PSGS("alwaysOpen", JSGetAlwaysOpen, JSSetAlwaysOpen, JSPROP_ENUMERATE),
             JS_PS_END};
         static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
         static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
     };
 }
