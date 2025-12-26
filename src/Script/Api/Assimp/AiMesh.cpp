#include "AiMesh.h"
#include "AiFace.h"
#include "../../JSHelper.h"
#include <assimp/mesh.h>
#include <assimp/types.h>
#include <js/Array.h>
#include <assimp/Importer.hpp>
#include <js/ArrayBuffer.h>

namespace HS::Script::Api
{
    void AiMesh::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    bool AiMesh::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .Mesh = nullptr,
            .Importer = Ref<Assimp::Importer>{nullptr},
            .Vertices = JS::Heap<JSObject*>{nullptr},
            .Normals = JS::Heap<JSObject*>{nullptr},
            .Tangents = JS::Heap<JSObject*>{nullptr},
            .Bitangents = JS::Heap<JSObject*>{nullptr},
            .UVs = JS::Heap<JSObject*>{nullptr},
            .Colors = JS::Heap<JSObject*>{nullptr},
            .Faces = JS::Heap<JSObject*>{nullptr}
        });
        return true;
    }

    void AiMesh::Trace(JSTracer* trc, JSObject* obj)
    {
        // Trace any cached buffers/arrays to keep them alive.
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->Vertices, "AiMesh::Vertices");
        JS::TraceEdge(trc, &data->Normals, "AiMesh::Normals");
        JS::TraceEdge(trc, &data->Tangents, "AiMesh::Tangents");
        JS::TraceEdge(trc, &data->Bitangents, "AiMesh::Bitangents");
        JS::TraceEdge(trc, &data->UVs, "AiMesh::UVs");
        JS::TraceEdge(trc, &data->Colors, "AiMesh::Colors");
        JS::TraceEdge(trc, &data->Faces, "AiMesh::Faces");
    }

    AiMesh* AiMesh::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return wrap;
    }

    AiMesh* AiMesh::Create(JSContext* cx, const ::aiMesh* mesh, Ref<Assimp::Importer>& importer)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();

        data->Mesh = mesh; // non-owning, lifetime tied to scene
        data->Importer = importer;
        return inst;
    }

    bool AiMesh::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiMesh cannot be constructed directly");
        return false;
    }

    // Readonly property getters
    bool AiMesh::JSGetPrimitiveType(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        const ::aiMesh* mesh = FromObject(thisObj)->GetData()->Mesh;
        u32 val = 0;
        if (mesh) val = static_cast<u32>(mesh->mPrimitiveTypes);
        args.rval().setInt32(static_cast<int32_t>(val));
        return true;
    }

    bool AiMesh::JSGetVertexCount(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        const ::aiMesh* mesh = FromObject(thisObj)->GetData()->Mesh;
        args.rval().setInt32(mesh->mNumVertices);
        return true;
    }

    bool AiMesh::JSGetFaceCount(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        const ::aiMesh* mesh = FromObject(thisObj)->GetData()->Mesh;
        args.rval().setInt32(mesh->mNumFaces);
        return true;
    }

    // Helper to create ArrayBuffer from contiguous float triples (vec3 array)
    static JSObject* CreateArrayBufferFromVec3(JSContext* cx, const aiVector3D* src, u32 count)
    {
        if (!src || count == 0)
        {
            // Return an empty ArrayBuffer
            JS::RootedObject empty(cx, JS::NewArrayBuffer(cx, 0));
            return empty;
        }
        // Each aiVector3D has 3 floats (x,y,z)
        size_t floatCount = static_cast<size_t>(count) * 3;
        size_t byteSize = floatCount * sizeof(float);
        void* buf = JS_malloc(cx, byteSize);
        if (!buf)
        {
            JS_ReportOutOfMemory(cx);
            return nullptr;
        }
        float* dst = static_cast<float*>(buf);
        for (u32 i = 0; i < count; ++i)
        {
            dst[i*3 + 0] = src[i].x;
            dst[i*3 + 1] = src[i].y;
            dst[i*3 + 2] = src[i].z;
        }
        JSObject* ab = JS::NewArrayBufferWithContents(cx, byteSize, buf, JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory);
        if (!ab)
        {
            JS_free(cx, buf);
            return nullptr;
        }
        return ab;
    }

    bool AiMesh::JSGetVertices(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->Vertices)
        {
            args.rval().setObject(*data->Vertices);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;
        JS::RootedObject ab(cx, CreateArrayBufferFromVec3(cx, mesh ? mesh->mVertices : nullptr, mesh ? mesh->mNumVertices : 0));
        HS_JS_ASSERT(cx, ab, "Failed to create vertices ArrayBuffer");
        data->Vertices = ab;
        args.rval().setObject(*ab);
        return true;
    }

    bool AiMesh::JSGetNormals(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->Normals)
        {
            args.rval().setObject(*data->Normals);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;
        JS::RootedObject ab(cx, CreateArrayBufferFromVec3(cx, mesh ? mesh->mNormals : nullptr, mesh ? mesh->mNumVertices : 0));
        HS_JS_ASSERT(cx, ab, "Failed to create normals ArrayBuffer");
        data->Normals = ab;
        args.rval().setObject(*ab);
        return true;
    }

    bool AiMesh::JSGetTangents(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->Tangents)
        {
            args.rval().setObject(*data->Tangents);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;
        JS::RootedObject ab(cx, CreateArrayBufferFromVec3(cx, mesh ? mesh->mTangents : nullptr, mesh ? mesh->mNumVertices : 0));
        HS_JS_ASSERT(cx, ab, "Failed to create tangents ArrayBuffer");
        data->Tangents = ab;
        args.rval().setObject(*ab);
        return true;
    }

    bool AiMesh::JSGetBitangents(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->Bitangents)
        {
            args.rval().setObject(*data->Bitangents);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;
        JS::RootedObject ab(cx, CreateArrayBufferFromVec3(cx, mesh ? mesh->mBitangents : nullptr, mesh ? mesh->mNumVertices : 0));
        HS_JS_ASSERT(cx, ab, "Failed to create bitangents ArrayBuffer");
        data->Bitangents = ab;
        args.rval().setObject(*ab);
        return true;
    }

    bool AiMesh::JSGetUVs(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->UVs)
        {
            args.rval().setObject(*data->UVs);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;

        // aiMesh supports up to AI_MAX_NUMBER_OF_TEXTURECOORDS (typically 8) UV channels
        u32 channelCount = 0;
        if (mesh)
        {
            for (u32 i = 0; i < AI_MAX_NUMBER_OF_TEXTURECOORDS; ++i)
            {
                if (mesh->mTextureCoords[i]) channelCount++; else break; // assume contiguous from 0
            }
        }
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, channelCount));
        HS_JS_ASSERT(cx, arr, "Failed to create UVs array");

        if (mesh)
        {
            u32 vertexCount = mesh->mNumVertices;
            for (u32 ch = 0, outIndex = 0; ch < channelCount; ++ch, ++outIndex)
            {
                const aiVector3D* src = mesh->mTextureCoords[ch]; // Assimp stores as 3D, z may be 0
                // Pack as float32 [u,v] pairs ignoring z
                size_t floatCount = static_cast<size_t>(vertexCount) * 2;
                size_t byteSize = floatCount * sizeof(float);
                void* buf = JS_malloc(cx, byteSize);
                HS_JS_ASSERT(cx, buf, "Out of memory creating UV channel ArrayBuffer");
                float* dst = static_cast<float*>(buf);
                switch (mesh->mNumUVComponents[ch])
                {
                case 2:
                    for (u32 v = 0; v < vertexCount; ++v)
                    {
                        dst[v*2 + 0] = src[v].x;
                        dst[v*2 + 1] = src[v].y;
                    }
                    break;
                case 3:
                    for (u32 v = 0; v < vertexCount; ++v)
                    {
                        dst[v*3 + 0] = src[v].x;
                        dst[v*3 + 1] = src[v].y;
                        dst[v*3 + 2] = src[v].z;
                    }
                    break;
                default:
                    HS_JS_ASSERT(cx, false, "Invalid UV channel array size");
                }

                JS::RootedObject ab(cx, JS::NewArrayBufferWithContents(cx, byteSize, buf, JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory));
                HS_JS_ASSERT(cx, ab, "Failed to create UV ArrayBuffer");
                JS::RootedValue val(cx, JS::ObjectValue(*ab));
                JS_DefineElement(cx, arr, outIndex, val, JSPROP_ENUMERATE);
            }
        }
        data->UVs = arr;
        args.rval().setObject(*arr);
        return true;
    }

    bool AiMesh::JSGetUVComponentCount(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        const ::aiMesh* mesh = data->Mesh;

        u32 channelCount = 0;
        if (mesh)
        {
            for (u32 i = 0; i < AI_MAX_NUMBER_OF_TEXTURECOORDS; ++i)
            {
                if (mesh->mTextureCoords[i]) channelCount++; else break;
            }
        }

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, channelCount));
        HS_JS_ASSERT(cx, arr, "Failed to create numUVComponents array");

        if (mesh)
        {
            for (u32 ch = 0; ch < channelCount; ++ch)
            {
                i32 comps = static_cast<i32>(mesh->mNumUVComponents[ch]);
                JS::RootedValue val(cx);
                val.setInt32(comps);
                JS_DefineElement(cx, arr, ch, val, JSPROP_ENUMERATE);
            }
        }

        args.rval().setObject(*arr);
        return true;
    }

    bool AiMesh::JSGetColors(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();
        if (data->Colors)
        {
            args.rval().setObject(*data->Colors);
            return true;
        }
        const ::aiMesh* mesh = data->Mesh;

        u32 channelCount = 0;
        if (mesh)
        {
            for (u32 i = 0; i < AI_MAX_NUMBER_OF_COLOR_SETS; ++i)
            {
                if (mesh->mColors[i]) channelCount++; else break; // contiguous assumption
            }
        }
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, channelCount));
        HS_JS_ASSERT(cx, arr, "Failed to create colors array");

        if (mesh)
        {
            u32 vertexCount = mesh->mNumVertices;
            for (u32 ch = 0, outIndex = 0; ch < channelCount; ++ch, ++outIndex)
            {
                const aiColor4D* src = mesh->mColors[ch];
                size_t floatCount = static_cast<size_t>(vertexCount) * 4; // RGBA
                size_t byteSize = floatCount * sizeof(float);
                void* buf = JS_malloc(cx, byteSize);
                HS_JS_ASSERT(cx, buf, "Out of memory creating color channel ArrayBuffer");
                float* dst = static_cast<float*>(buf);
                for (u32 v = 0; v < vertexCount; ++v)
                {
                    dst[v*4 + 0] = src[v].r;
                    dst[v*4 + 1] = src[v].g;
                    dst[v*4 + 2] = src[v].b;
                    dst[v*4 + 3] = src[v].a;
                }
                JS::RootedObject ab(cx, JS::NewArrayBufferWithContents(cx, byteSize, buf, JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory));
                HS_JS_ASSERT(cx, ab, "Failed to create color ArrayBuffer");
                JS::RootedValue val(cx, JS::ObjectValue(*ab));
                JS_DefineElement(cx, arr, outIndex, val, JSPROP_ENUMERATE);
            }
        }
        data->Colors = arr;
        args.rval().setObject(*arr);
        return true;
    }

    bool AiMesh::JSGetMaterialIndex(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        const ::aiMesh* mesh = FromObject(thisObj)->GetData()->Mesh;
        args.rval().setInt32(mesh->mMaterialIndex);
        return true;
    }

    bool AiMesh::JSGetName(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        const ::aiMesh* mesh = FromObject(thisObj)->GetData()->Mesh;
        const char* name = "";
        size_t len = 0;
        name = mesh->mName.C_Str();
        len = std::strlen(name);
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name, len));
        HS_JS_ASSERT(cx, jsstr, "Failed to allocate mesh name string");
        args.rval().setString(jsstr);
        return true;
    }

    bool AiMesh::JSGetFaces(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMesh this object");
        auto* data = FromObject(thisObj)->GetData();

        if (data->Faces)
        {
            args.rval().setObject(*data->Faces);
            return true;
        }

        const ::aiMesh* mesh = data->Mesh;
        u32 faceCount = mesh ? static_cast<u32>(mesh->mNumFaces) : 0u;
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, faceCount));
        HS_JS_ASSERT(cx, arr, "Failed to create faces array");

        for (u32 i = 0; i < faceCount; ++i)
        {
            const ::aiFace* face = &mesh->mFaces[i];
            auto* faceWrap = AiFace::Create(cx, face, thisObj);
            HS_JS_ASSERT(cx, faceWrap, "Failed to create AiFace wrapper");
            JS::RootedObject faceObj(cx, AiFace::AsObject(faceWrap));
            JS::RootedValue v(cx, JS::ObjectValue(*faceObj));
            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }

        data->Faces = arr;
        args.rval().setObject(*arr);
        return true;
    }

    void AiMesh::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Define a global object with primitive type enum values (AiMeshPrimitiveType)
        JS::RootedObject primObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, primObj, "Point", aiPrimitiveType_POINT);
        JSHelper::SetPropertyInt32(cx, primObj, "Line", aiPrimitiveType_LINE);
        JSHelper::SetPropertyInt32(cx, primObj, "Triangle", aiPrimitiveType_TRIANGLE);
        JSHelper::SetPropertyInt32(cx, primObj, "Polygon", aiPrimitiveType_POLYGON);
        JSHelper::SetPropertyInt32(cx, primObj, "NgonEncodingFlag", aiPrimitiveType_NGONEncodingFlag);

         // Attach as global property
         JS::RootedValue primVal(cx, JS::ObjectValue(*primObj));
         JS_SetProperty(cx, global, "AiPrimitiveType", primVal);
     }
 }
