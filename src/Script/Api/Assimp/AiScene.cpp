#include "AiScene.h"
#include "AiMesh.h"
#include "AiNode.h"
#include "AiMaterial.h"
#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <js/Array.h>

namespace HS::Script::Api
{
    void AiScene::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    bool AiScene::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .Scene = nullptr,
            .Importer = Ref<Assimp::Importer>{nullptr},
            .MeshesArray = JS::Heap<JSObject*>{nullptr},
            .RootNode = JS::Heap<JSObject*>{nullptr},
            .MaterialsArray = JS::Heap<JSObject*>{nullptr}
        });

        return true;
    }

    void AiScene::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->MeshesArray, "AiScene::MeshesArray");
        JS::TraceEdge(trc, &data->RootNode, "AiScene::RootNode");
        JS::TraceEdge(trc, &data->MaterialsArray, "AiScene::MaterialsArray");
    }

    AiScene* AiScene::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    AiScene* AiScene::Create(JSContext* cx, Ref<Assimp::Importer>& importer)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();

        data->Importer = importer; // copy the shared ref into the wrapper
        data->Scene = data->Importer->GetScene();

        return inst;
    }

    bool AiScene::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiScene cannot be constructed directly");
        return false;
    }

    // Readonly property getters
    bool AiScene::JSGetMeshCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumMeshes);
        return true;
    }

    bool AiScene::JSGetMaterialCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumMaterials);
        return true;
    }

    bool AiScene::JSGetAnimationCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumAnimations);
        return true;
    }

    bool AiScene::JSGetTextureCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumTextures);
        return true;
    }

    bool AiScene::JSGetLightCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumLights);
        return true;
    }

    bool AiScene::JSGetCameraCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiScene* scene = FromObject(thisObj)->GetData()->Scene;

        args.rval().setInt32(scene->mNumCameras);
        return true;
    }

    bool AiScene::JSGetMeshes(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        const ::aiScene* scene = data->Scene;

        // If a cached array exists, return it
        if (data->MeshesArray)
        {
            JS::RootedObject cachedArr(cx, data->MeshesArray);

            args.rval().setObject(*cachedArr);
            return true;
        }

        // If no scene or no meshes, return and cache an empty array
        u32 meshCount = scene->mNumMeshes;

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, meshCount));

        for (u32 i = 0; i < meshCount; ++i)
        {
            const ::aiMesh* nativeMesh = scene->mMeshes[i];
            auto* meshWrap = AiMesh::Create(cx, nativeMesh, data->Importer);

            JS::RootedObject meshObj(cx, AiMesh::AsObject(meshWrap));
            JS::RootedValue v(cx, JS::ObjectValue(*meshObj));

            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }

        data->MeshesArray = arr;

        args.rval().setObject(*arr);
        return true;
    }

    bool AiScene::JSGetMaterials(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        const ::aiScene* scene = data->Scene;

        if (data->MaterialsArray)
        {
            JS::RootedObject cached(cx, data->MaterialsArray);

            args.rval().setObject(*cached);
            return true;
        }

        u32 matCount = scene->mNumMaterials;

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, matCount));

        for (u32 i = 0; i < matCount; ++i)
        {
            const ::aiMaterial* nativeMat = scene->mMaterials[i];
            auto* matWrap = AiMaterial::Create(cx, nativeMat, data->Importer);

            JS::RootedObject matObj(cx, AiMaterial::AsObject(matWrap));
            JS::RootedValue v(cx, JS::ObjectValue(*matObj));

            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }

        data->MaterialsArray = arr;

        args.rval().setObject(*arr);
        return true;
    }

    bool AiScene::JSGetRootNode(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        const ::aiScene* scene = data->Scene;

        if (data->RootNode)
        {
            JS::RootedObject cached(cx, data->RootNode);

            args.rval().setObject(*cached);
            return true;
        }

        auto* nodeWrap = AiNode::Create(cx, scene->mRootNode, data->Importer);
        JS::RootedObject nodeObj(cx, AiNode::AsObject(nodeWrap));
        data->RootNode = nodeObj;

        args.rval().setObject(*nodeObj);
        return true;
    }

    void AiScene::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
