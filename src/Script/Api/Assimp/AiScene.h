#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

// Forward declare Assimp types
struct aiScene;
namespace Assimp { class Importer; }

namespace HS::Script::Api
{
    struct AiScene
    {
        struct Data
        {
            const ::aiScene* Scene{nullptr};
            Ref<Assimp::Importer> Importer; // Owns the scene (shared ownership)
            // Keep a persistent JS reference to the meshes array so it can be
            // traced and reused; individual mesh wrappers live as elements of this array.
            JS::Heap<JSObject*> MeshesArray{nullptr};
            // Cache root node wrapper
            JS::Heap<JSObject*> RootNode{nullptr};
            // Cache materials array wrapper
            JS::Heap<JSObject*> MaterialsArray{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(AiScene)
        SCRIPT_DATA_METHODS(Data)

        static AiScene* Create(JSContext* cx); // internal use
        static AiScene* Create(JSContext* cx, Ref<Assimp::Importer>& importer); // wrap importer & its scene
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Readonly property getters
        static bool JSGetMeshCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMaterialCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetAnimationCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetTextureCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetLightCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetCameraCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMeshes(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMaterials(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetRootNode(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FS_END
        };

        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("meshCount", JSGetMeshCount, JSPROP_ENUMERATE),
            JS_PSG("materials", JSGetMaterials, JSPROP_ENUMERATE),
            JS_PSG("meshes", JSGetMeshes, JSPROP_ENUMERATE),
            JS_PSG("rootNode", JSGetRootNode, JSPROP_ENUMERATE),
            JS_PSG("materialCount", JSGetMaterialCount, JSPROP_ENUMERATE),
            JS_PSG("animationCount", JSGetAnimationCount, JSPROP_ENUMERATE),
            JS_PSG("textureCount", JSGetTextureCount, JSPROP_ENUMERATE),
            JS_PSG("lightCount", JSGetLightCount, JSPROP_ENUMERATE),
            JS_PSG("cameraCount", JSGetCameraCount, JSPROP_ENUMERATE),
            JS_PS_END
        };

        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
