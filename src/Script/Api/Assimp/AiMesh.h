#pragma once

#include "../../../HS.h"
#include "../../JSEngine.h"

// Forward declare aiMesh
struct aiMesh;
namespace Assimp { class Importer; }

namespace HS::Script::Api
{
    struct AiScene; // forward declare parent type
    struct AiMesh
    {
        struct Data
        {
            const ::aiMesh* Mesh{nullptr};
            // Keep the Assimp Importer ref so the underlying aiMesh pointer remains valid.
            Ref<Assimp::Importer> Importer{nullptr};
            JS::Heap<JSObject*> Vertices{nullptr};
            JS::Heap<JSObject*> Normals{nullptr};
            JS::Heap<JSObject*> Tangents{nullptr};
            JS::Heap<JSObject*> Bitangents{nullptr};
            JS::Heap<JSObject*> UVs{nullptr};
            JS::Heap<JSObject*> Colors{nullptr};
            JS::Heap<JSObject*> Faces{nullptr};
        };

        enum Slots { DataSlot, SlotCount };


        SCRIPT_OBJECT(AiMesh)
        SCRIPT_DATA_METHODS(Data)

        static AiMesh* Create(JSContext* cx);
        static AiMesh* Create(JSContext* cx, const ::aiMesh* mesh, Ref<Assimp::Importer>& importer); // pass importer ref
        static bool InitPrivateData(JSContext* cx, JSObject* obj);
        static void Initialize(JSContext* cx, const JS::RootedObject& global);
        static bool Constructor(JSContext* cx, u32 argc, JS::Value* vp);

        // Finalize/Trace are declared by SCRIPT_OBJECT

        // Readonly property getters
        static bool JSGetPrimitiveType(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetVertexCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFaceCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetVertices(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetNormals(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetTangents(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetBitangents(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetUVs(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetUVComponentCount(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetColors(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetMaterialIndex(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetName(JSContext* cx, u32 argc, JS::Value* vp);
        static bool JSGetFaces(JSContext* cx, u32 argc, JS::Value* vp);

        static constexpr JSFunctionSpec Methods[] = {JS_FS_END};
        static constexpr JSPropertySpec Properties[] = {
            JS_PSG("primitiveType", JSGetPrimitiveType, JSPROP_ENUMERATE),
            JS_PSG("vertexCount", JSGetVertexCount, JSPROP_ENUMERATE),
            JS_PSG("faceCount", JSGetFaceCount, JSPROP_ENUMERATE),
            JS_PSG("vertices", JSGetVertices, JSPROP_ENUMERATE),
            JS_PSG("normals", JSGetNormals, JSPROP_ENUMERATE),
            JS_PSG("tangents", JSGetTangents, JSPROP_ENUMERATE),
            JS_PSG("bitangents", JSGetBitangents, JSPROP_ENUMERATE),
            JS_PSG("uvs", JSGetUVs, JSPROP_ENUMERATE),
            JS_PSG("uvComponentCount", JSGetUVComponentCount, JSPROP_ENUMERATE),
            JS_PSG("colors", JSGetColors, JSPROP_ENUMERATE),
            JS_PSG("faces", JSGetFaces, JSPROP_ENUMERATE),
            JS_PSG("materialIndex", JSGetMaterialIndex, JSPROP_ENUMERATE),
            JS_PSG("name", JSGetName, JSPROP_ENUMERATE),
            JS_PS_END
        };
        static constexpr JSFunctionSpec StaticMethods[] = {JS_FS_END};
        static constexpr JSPropertySpec StaticProperties[] = {JS_PS_END};
    };
}
