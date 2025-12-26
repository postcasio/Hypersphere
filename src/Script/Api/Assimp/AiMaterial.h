#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

// Forward declare aiMaterial
struct aiMaterial;
namespace Assimp { class Importer; }

namespace HS::Script::Api
{
    struct AiMaterial
    {
        struct Data
        {
            const ::aiMaterial* Material{nullptr};
            // Keep parent AiScene Importer alive so underlying material pointer remains valid.
            Ref<Assimp::Importer> Importer{nullptr};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(AiMaterial)
        SCRIPT_DATA_METHODS(Data)

        static AiMaterial* Create(JSContext* cx);
        static AiMaterial* Create(JSContext* cx, const ::aiMaterial* mat, Ref<Assimp::Importer>& importer);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Readonly property getters
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);

        // Methods
        // GetTextureCount(type) -> returns the number of textures of the given aiTextureType
        static bool JSFuncGetTextureCount(JSContext* cx, u32 argc, JS::Value* vp);
        // GetTexture(type, index) -> returns an object with texture info (path, mapping, uvIndex, blend, op, mapMode, flags)
        static bool JSFuncGetTexture(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {
            JS_FN("getTextureCount", JSFuncGetTextureCount, 1, JSPROP_ENUMERATE),
            JS_FN("getTexture", JSFuncGetTexture, 2, JSPROP_ENUMERATE),
            JS_FS_END
        };
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
