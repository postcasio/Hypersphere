#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

// Forward declare aiNode from Assimp
struct aiNode;
namespace Assimp { class Importer; }

namespace HS::Script::Api
{
    struct AiNode
    {
        struct Data
        {
            const ::aiNode* Node{nullptr};
            // Keep Assimp Importer alive so underlying node pointer remains valid
            Ref<Assimp::Importer> Importer{nullptr};
            // Cached arrays
            JS::Heap<JSObject*> ChildrenArray{nullptr};
            JS::Heap<JSObject*> MeshIndicesArray{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(AiNode)
        SCRIPT_DATA_METHODS(Data)

        static AiNode* Create(JSContext* cx);
        static AiNode* Create(JSContext* cx, const ::aiNode* node, Ref<Assimp::Importer>& importer);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Readonly property getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetChildCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetChildren(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMeshCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMeshes(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PSG("childCount", JSGetChildCount, JSPROP_ENUMERATE),
            JS_PSG("children", JSGetChildren, JSPROP_ENUMERATE),
            JS_PSG("meshCount", JSGetMeshCount, JSPROP_ENUMERATE),
            JS_PSG("meshes", JSGetMeshes, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
