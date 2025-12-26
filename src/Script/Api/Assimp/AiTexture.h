#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"
#include <string>
#include <assimp/material.h>

namespace HS::Script::Api
{
    struct AiTexture
    {
        struct Data
        {
            std::string Path;
            aiTextureMapping Mapping{aiTextureMapping_UV};
            unsigned int UVIndex{0};
            float Blend{0.0f};
            aiTextureOp Op{aiTextureOp_Multiply};
            aiTextureMapMode MapMode{aiTextureMapMode_Wrap};
            int Flags{0};
        };

        enum Slots { DataSlot, SlotCount };

        SCRIPT_OBJECT(AiTexture)
        SCRIPT_DATA_METHODS(Data)

        static AiTexture* Create(JSContext* cx);
        static AiTexture* Create(JSContext* cx, const char* path, aiTextureMapping mapping, unsigned int uvIndex, float blend, aiTextureOp op, aiTextureMapMode mapMode, int flags);
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Readonly property getters
        static bool JSGetPath(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMapping(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetUVIndex(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetBlend(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetOp(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMapMode(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("path", JSGetPath, JSPROP_ENUMERATE),
            JS_PSG("mapping", JSGetMapping, JSPROP_ENUMERATE),
            JS_PSG("uvIndex", JSGetUVIndex, JSPROP_ENUMERATE),
            JS_PSG("blend", JSGetBlend, JSPROP_ENUMERATE),
            JS_PSG("op", JSGetOp, JSPROP_ENUMERATE),
            JS_PSG("mapMode", JSGetMapMode, JSPROP_ENUMERATE),
            JS_PSG("flags", JSGetFlags, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
