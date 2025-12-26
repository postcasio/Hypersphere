#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

// Forward declare aiFace
struct aiFace;

namespace HS::Script::Api
{
    struct AiFace
    {
        struct Data
        {
            const ::aiFace* Face{nullptr};
            // Keep parent AiMesh wrapper alive
            JS::Heap<JSObject*> ParentMesh{nullptr};
            // Cached indices ArrayBuffer
            JS::Heap<JSObject*> Indices{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(AiFace)
        SCRIPT_DATA_METHODS(Data)

        static AiFace* Create(JSContext* cx);
        static AiFace* Create(JSContext* cx, const ::aiFace* face, JSObject* parentMeshObj);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Readonly property getters
        static bool JSGetIndexCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetIndices(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("indexCount", JSGetIndexCount, JSPROP_ENUMERATE),
            JS_PSG("indices", JSGetIndices, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
