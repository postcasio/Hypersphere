#include "AiFace.h"
#include "AiMesh.h"
#include "../../JSHelper.h"
#include <assimp/mesh.h>
#include <js/Array.h>
#include <js/ArrayBuffer.h>

namespace HS::Script::Api
{
    void AiFace::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    bool AiFace::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .Face = nullptr,
            .ParentMesh = JS::Heap<JSObject*>{nullptr},
            .Indices = JS::Heap<JSObject*>{nullptr}
        });
        return true;
    }

    void AiFace::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->ParentMesh, "AiFace::ParentMesh");
        JS::TraceEdge(trc, &data->Indices, "AiFace::Indices");
    }

    AiFace* AiFace::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return wrap;
    }

    AiFace* AiFace::Create(JSContext* cx, const ::aiFace* face, JSObject* parentMeshObj)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);
        auto* data = wrap->GetData();
        data->Face = face; // non-owning
        data->ParentMesh = JS::Heap<JSObject*>{parentMeshObj};
        return wrap;
    }

    bool AiFace::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiFace cannot be constructed directly");
        return false;
    }

    bool AiFace::JSGetIndexCount(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiFace this object");
        const ::aiFace* face = FromObject(thisObj)->GetData()->Face;
        args.rval().setInt32(face->mNumIndices);
        return true;
    }

    bool AiFace::JSGetIndices(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiFace this object");
        auto* data = FromObject(thisObj)->GetData();

        // Return cached ArrayBuffer if already created
        if (data->Indices)
        {
            args.rval().setObject(*data->Indices);
            return true;
        }

        const ::aiFace* face = data->Face;
        u32 count = face ? static_cast<u32>(face->mNumIndices) : 0u;
        // If there are no indices, return an empty ArrayBuffer
        if (count == 0)
        {
            JS::RootedObject empty(cx, JS::NewArrayBuffer(cx, 0));
            HS_JS_ASSERT(cx, empty, "Failed to create empty ArrayBuffer for indices");
            data->Indices = empty;
            args.rval().setObject(*empty);
            return true;
        }

        const unsigned int* indices = (face && face->mIndices) ? face->mIndices : nullptr;
        size_t byteSize = static_cast<size_t>(count) * sizeof(int32_t);
        void* buf = JS_malloc(cx, byteSize);
        if (!buf)
        {
            JS_ReportOutOfMemory(cx);
            return false;
        }
        int32_t* dst = static_cast<int32_t*>(buf);
        for (u32 i = 0; i < count; ++i)
        {
            dst[i] = indices ? static_cast<int32_t>(indices[i]) : 0;
        }

        JS::RootedObject ab(cx, JS::NewArrayBufferWithContents(cx, byteSize, buf, JS::NewArrayBufferOutOfMemory::CallerMustFreeMemory));
        if (!ab)
        {
            JS_free(cx, buf);
            JS_ReportOutOfMemory(cx);
            return false;
        }
        data->Indices = ab;
        args.rval().setObject(*ab);
        return true;
    }

    void AiFace::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
