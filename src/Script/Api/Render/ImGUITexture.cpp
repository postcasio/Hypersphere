#include "ImGUITexture.h"
#include "Sampler.h"
#include "ImageView.h"
#include "../../../Render/Context.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void ImGUITexture::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void ImGUITexture::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->Sampler, "ImGUITexture::Sampler");
        JS::TraceEdge(trc, &data->ImageView, "ImGUITexture::ImageView");
    }

    ImGUITexture* ImGUITexture::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        return inst;
    }

    ImGUITexture* ImGUITexture::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool ImGUITexture::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{JS::Heap<JSObject*>{nullptr}, JS::Heap<JSObject*>{nullptr}, {}};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool ImGUITexture::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 2), "ImGUITexture constructor expects (sampler, imageView)");
        HS_JS_ASSERT(cx, args[0].isObject(), "ImGUITexture constructor expects a Sampler object as first argument");
        HS_JS_ASSERT(cx, args[1].isObject(), "ImGUITexture constructor expects an ImageView object as second argument");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &ImGUITexture::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid ImGUITexture 'this' object");

        auto* imageViewWrap = ImageView::FromObject(&args[0].toObject());
        HS_JS_ASSERT(cx, imageViewWrap && imageViewWrap->GetData() && imageViewWrap->GetData()->Native, "Invalid ImageView object");

        auto* samplerWrap = Sampler::FromObject(&args[1].toObject());
        HS_JS_ASSERT(cx, samplerWrap && samplerWrap->GetData() && samplerWrap->GetData()->Native, "Invalid Sampler object");

        // Create native ImGUITexture via Render::Context
        Ref<Render::ImGUITexture> native = Render::Context::Instance().CreateImGUITexture(
            *samplerWrap->GetData()->Native, *imageViewWrap->GetData()->Native);

        HS_JS_ASSERT(cx, native != nullptr, "Failed to create ImGUITexture");

        auto* data = FromObject(thisObj)->GetData();
        data->Native = std::move(native);
        data->Sampler = &args[0].toObject();
        data->ImageView = &args[1].toObject();

        args.rval().setObject(*thisObj);
        return true;
    }

    void ImGUITexture::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };
    }
}
