#include "ImageView.h"
#include "Image.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void ImageView::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        delete data; // JS::Heap fields don't need manual free; they are GC-traced via Trace
    }

    void ImageView::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        // Trace the JS Image reference so GC knows it's reachable
        JS::TraceEdge(trc, &data->Image, "ImageView::Image");
    }

    ImageView* ImageView::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    ImageView* ImageView::Create(JSContext* cx, Ref<Render::ImageView> imageView, JS::HandleObject imageJsObj)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(imageView);
        inst->GetData()->Image = imageJsObj.get();
        return inst;
    }

    ImageView* ImageView::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool ImageView::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{JS::Heap<JSObject*>{nullptr}, {}};
        FromObject(obj)->SetData(data);
        return true;
    }

    // Helper: read ImageViewInfo from a JS object. Requires an `image` JS Image object.
    static bool ReadImageViewInfo(JSContext* cx, JS::HandleObject obj, Render::ImageViewInfo& out,
                                  JS::MutableHandleObject outImageJs)
    {
        // image (required): must be an Image JS object
        bool hasImage = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "image", hasImage),
                     "ImageViewInfo.image: failed to query property");
        HS_JS_ASSERT(cx, hasImage, "ImageViewInfo.image is required");
        JS::RootedObject imageJs(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, obj, "image", &imageJs),
                     "ImageViewInfo.image must be an object");
        // Extract native image from the JS Image wrapper
        auto* imageWrapper = Image::FromObject(imageJs);
        HS_JS_ASSERT(cx, imageWrapper != nullptr, "ImageViewInfo.image: invalid Image object");
        HS_JS_ASSERT(cx, imageWrapper->GetData() != nullptr && imageWrapper->GetData()->Native != nullptr,
                     "ImageViewInfo.image: missing native image");
        out.Image = imageWrapper->GetData()->Native;
        outImageJs.set(imageJs);

        // name (optional)
        std::string name;
        if (JSHelper::GetPropertyString(cx, obj, "name", name))
        {
            out.Name = name;
        }

        // viewType (optional, numeric)
        bool hasViewType = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "viewType", hasViewType),
                     "ImageViewInfo.viewType: failed to query property");
        if (hasViewType)
        {
            u32 viewType = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "viewType", viewType),
                         "ImageViewInfo.viewType must be a number");
            out.ViewType = static_cast<vk::ImageViewType>(viewType);
        }

        // baseMipLevel, mipLevels, baseArrayLayer, arrayLayers (optionals)
        u32 u = 0;
        if (JSHelper::GetPropertyUint32(cx, obj, "baseMipLevel", u)) out.BaseMipLevel = u;
        if (JSHelper::GetPropertyUint32(cx, obj, "mipLevels", u)) out.MipLevels = u;
        if (JSHelper::GetPropertyUint32(cx, obj, "baseArrayLayer", u)) out.BaseArrayLayer = u;
        if (JSHelper::GetPropertyUint32(cx, obj, "arrayLayers", u)) out.ArrayLayers = u;

        // components (optional): object with r,g,b,a numeric swizzles
        bool hasComponents = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "components", hasComponents),
                     "ImageViewInfo.components: failed to query property");
        if (hasComponents)
        {
            JS::RootedObject comp(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyObject(cx, obj, "components", &comp),
                         "ImageViewInfo.components must be an object");
            u32 r = static_cast<u32>(vk::ComponentSwizzle::eIdentity),
                     g = static_cast<u32>(vk::ComponentSwizzle::eIdentity),
                     b = static_cast<u32>(vk::ComponentSwizzle::eIdentity),
                     a = static_cast<u32>(vk::ComponentSwizzle::eIdentity);
            JSHelper::GetPropertyUint32(cx, comp, "r", r);
            JSHelper::GetPropertyUint32(cx, comp, "g", g);
            JSHelper::GetPropertyUint32(cx, comp, "b", b);
            JSHelper::GetPropertyUint32(cx, comp, "a", a);
            out.Components = {
                static_cast<vk::ComponentSwizzle>(r), static_cast<vk::ComponentSwizzle>(g),
                static_cast<vk::ComponentSwizzle>(b), static_cast<vk::ComponentSwizzle>(a)
            };
        }

        // flags (optional) — pass-through as numeric if provided
        bool hasFlags = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "flags", hasFlags),
                     "ImageViewInfo.flags: failed to query property");
        if (hasFlags)
        {
            u32 flags = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "flags", flags),
                         "ImageViewInfo.flags must be a number");
            out.Flags = static_cast<vk::ImageViewCreateFlags>(flags);
        }

        return true;
    }

    bool ImageView::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "ImageView constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "ImageView constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx)));
        HS_JS_ASSERT(cx, thisObj, "Invalid ImageView 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        Render::ImageViewInfo info{};
        JS::RootedObject imageJs(cx);
        HS_JS_ASSERT(cx, ReadImageViewInfo(cx, options, info, &imageJs), "Invalid ImageView options");

        auto native = Render::ImageView::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create ImageView");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->Image = imageJs;

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool ImageView::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ImageView this object");
        auto* self = FromObject(thisObj);
        const auto name = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool ImageView::JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ImageView this object");
        auto* self = FromObject(thisObj);
        args.rval().setNumber(static_cast<u32>(self->GetData()->Native->GetFormat()));
        return true;
    }

    bool ImageView::JSGetImage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid ImageView this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->Image, "ImageView has no Image reference");
        args.rval().setObject(*self->GetData()->Image);
        return true;
    }

    void ImageView::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose enums/bitmasks required by ImageView
        // ImageViewType
        JS::RootedObject viewType(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, viewType, "e1D", static_cast<u32>(vk::ImageViewType::e1D));
        JSHelper::SetPropertyUint32(cx, viewType, "e2D", static_cast<u32>(vk::ImageViewType::e2D));
        JSHelper::SetPropertyUint32(cx, viewType, "e3D", static_cast<u32>(vk::ImageViewType::e3D));
        JSHelper::SetPropertyUint32(cx, viewType, "eCube", static_cast<u32>(vk::ImageViewType::eCube));
        JSHelper::SetPropertyUint32(cx, viewType, "e1DArray", static_cast<u32>(vk::ImageViewType::e1DArray));
        JSHelper::SetPropertyUint32(cx, viewType, "e2DArray", static_cast<u32>(vk::ImageViewType::e2DArray));
        JSHelper::SetPropertyUint32(cx, viewType, "eCubeArray", static_cast<u32>(vk::ImageViewType::eCubeArray));
        JS::RootedValue viewTypeVal(cx, JS::ObjectValue(*viewType));
        JS_SetProperty(cx, global, "ImageViewType", viewTypeVal);

        // ComponentSwizzle
        JS::RootedObject swiz(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, swiz, "eIdentity", static_cast<u32>(vk::ComponentSwizzle::eIdentity));
        JSHelper::SetPropertyUint32(cx, swiz, "eZero", static_cast<u32>(vk::ComponentSwizzle::eZero));
        JSHelper::SetPropertyUint32(cx, swiz, "eOne", static_cast<u32>(vk::ComponentSwizzle::eOne));
        JSHelper::SetPropertyUint32(cx, swiz, "eR", static_cast<u32>(vk::ComponentSwizzle::eR));
        JSHelper::SetPropertyUint32(cx, swiz, "eG", static_cast<u32>(vk::ComponentSwizzle::eG));
        JSHelper::SetPropertyUint32(cx, swiz, "eB", static_cast<u32>(vk::ComponentSwizzle::eB));
        JSHelper::SetPropertyUint32(cx, swiz, "eA", static_cast<u32>(vk::ComponentSwizzle::eA));
        JS::RootedValue swizVal(cx, JS::ObjectValue(*swiz));
        JS_SetProperty(cx, global, "ComponentSwizzle", swizVal);

        // ImageViewCreateFlags (exact set requested; no extension guards)
        JS::RootedObject flags(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, flags, "eFragmentDensityMapDynamicEXT",
                                    static_cast<u32>(vk::ImageViewCreateFlagBits::eFragmentDensityMapDynamicEXT));
        JSHelper::SetPropertyUint32(cx, flags, "eDescriptorBufferCaptureReplayEXT",
                                    static_cast<u32>(
                                        vk::ImageViewCreateFlagBits::eDescriptorBufferCaptureReplayEXT));
        JSHelper::SetPropertyUint32(cx, flags, "eFragmentDensityMapDeferredEXT",
                                    static_cast<u32>(vk::ImageViewCreateFlagBits::eFragmentDensityMapDeferredEXT));
        JS::RootedValue flagsVal(cx, JS::ObjectValue(*flags));
        JS_SetProperty(cx, global, "ImageViewCreateFlags", flagsVal);
    }
}
