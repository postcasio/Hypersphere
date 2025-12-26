#include "AiNode.h"
#include "AiScene.h"
#include "../../JSHelper.h"
#include <assimp/scene.h>
#include <js/Array.h>
#include <assimp/Importer.hpp>

namespace HS::Script::Api
{
    void AiNode::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    bool AiNode::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .Node = nullptr,
            .Importer = Ref<Assimp::Importer>{nullptr},
            .ChildrenArray = JS::Heap<JSObject*>{nullptr},
            .MeshIndicesArray = JS::Heap<JSObject*>{nullptr}
        });
        return true;
    }

    void AiNode::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->ChildrenArray, "AiNode::ChildrenArray");
        JS::TraceEdge(trc, &data->MeshIndicesArray, "AiNode::MeshIndicesArray");
    }

    AiNode* AiNode::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return wrap;
    }

    AiNode* AiNode::Create(JSContext* cx, const ::aiNode* node, Ref<Assimp::Importer>& importer)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();

        data->Node = node; // non-owning
        data->Importer = importer;

        return inst;
    }

    bool AiNode::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiNode cannot be constructed directly");
        return false;
    }

    bool AiNode::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiNode this object");
        const ::aiNode* node = FromObject(thisObj)->GetData()->Node;
        const char* name = node ? node->mName.C_Str() : "";
        JS::RootedString jsstr(cx, JS_NewStringCopyZ(cx, name));
        HS_JS_ASSERT(cx, jsstr, "Failed to allocate node name string");
        args.rval().setString(jsstr);
        return true;
    }

    bool AiNode::JSGetChildCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiNode this object");
        const ::aiNode* node = FromObject(thisObj)->GetData()->Node;
        args.rval().setInt32(node->mNumChildren);
        return true;
    }

    bool AiNode::JSGetChildren(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiNode this object");
        auto* data = FromObject(thisObj)->GetData();
        const ::aiNode* node = data->Node;

        if (data->ChildrenArray.get())
        {
            JS::RootedObject cached(cx, data->ChildrenArray);
            args.rval().setObject(*cached);
            return true;
        }

        u32 childCount = node ? static_cast<u32>(node->mNumChildren) : 0u;
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, childCount));
        HS_JS_ASSERT(cx, arr, "Failed to create children array");

        for (u32 i = 0; i < childCount; ++i)
        {
            const ::aiNode* child = node->mChildren[i];
            auto* childWrap = AiNode::Create(cx, child, data->Importer);
            HS_JS_ASSERT(cx, childWrap, "Failed to create AiNode child wrapper");
            JS::RootedObject childObj(cx, AiNode::AsObject(childWrap));
            JS::RootedValue v(cx, JS::ObjectValue(*childObj));
            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }

        data->ChildrenArray = arr;
        args.rval().setObject(*arr);
        return true;
    }

    bool AiNode::JSGetMeshCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiNode this object");
        const ::aiNode* node = FromObject(thisObj)->GetData()->Node;
        args.rval().setInt32(node->mNumMeshes);
        return true;
    }

    bool AiNode::JSGetMeshes(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiNode this object");
        auto* data = FromObject(thisObj)->GetData();
        const ::aiNode* node = data->Node;

        if (data->MeshIndicesArray.get())
        {
            JS::RootedObject cached(cx, data->MeshIndicesArray);
            args.rval().setObject(*cached);
            return true;
        }

        u32 meshCount = node ? static_cast<u32>(node->mNumMeshes) : 0u;
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, meshCount));
        HS_JS_ASSERT(cx, arr, "Failed to create mesh indices array");

        for (u32 i = 0; i < meshCount; ++i)
        {
            u32 idx = node->mMeshes[i];
            JS_DefineElement(cx, arr, i, idx, JSPROP_ENUMERATE);
        }

        data->MeshIndicesArray = arr;
        args.rval().setObject(*arr);
        return true;
    }

    void AiNode::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
