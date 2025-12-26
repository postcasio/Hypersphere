#include "Image.h"
#include "../Math/UVec3.h"
#include "../../JSHelper.h"
#include <utility>
#include <js/Array.h>
#include <js/ArrayBuffer.h>

// Add includes needed for unwrapping a CommandBuffer passed from JS
#include "CommandBuffer.h"
#include "../../JSHelper2.h"

namespace HS::Script::Api
{
    // Parses a JS object with lowerCamelCase keys into HS::Render::ImageInfo.
    // Recognized keys:
    // - name: string
    // - extent: [x, y, z] (array of 3 numbers)
    // - mipLevels: number
    // - layers: number
    // - format: number (vk::Format) [required]
    // - type: number (vk::ImageType)
    // - usage: number (vk::ImageUsageFlags bitmask) [required]
    // Missing optional properties are ignored, leaving existing values in `out`.
    static bool ReadImageInfo(JSContext* cx, JS::HandleObject obj, Render::ImageInfo& out)
    {
        using Script::JSHelper;

        // name
        std::string name;
        if (JSHelper::GetPropertyString(cx, obj, "name", name))
        {
            out.Name = name;
        }

        // extent: array of 3 uint32
        // Use new helper (optional field)
        uvec3 extent{};
        if (JSHelper::GetPropertyUVec3(cx, obj, "extent", extent))
        {
            // basic validation similar to previous code: ensure non-zero? leave as-is, previous code didn't validate >0
            out.Extent = extent;
        }

        // mipLevels (optional)
        u32 mipLevels = 0;
        if (JSHelper::GetPropertyUint32(cx, obj, "mipLevels", mipLevels))
        {
            out.MipLevels = mipLevels;
        }

        // layers (optional)
        u32 layers = 0;
        if (JSHelper::GetPropertyUint32(cx, obj, "layers", layers))
        {
            out.Layers = layers;
        }

        // format (required, numeric)
        bool hasFormat = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "format", hasFormat),
                     "ImageInfo.format: failed to query property");
        HS_JS_ASSERT(cx, hasFormat, "ImageInfo.format is required");
        u32 format = 0;
        HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "format", format), "ImageInfo.format must be a number");
        out.Format = static_cast<vk::Format>(format);

        // type (optional, numeric if present)
        bool hasType = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "type", hasType), "ImageInfo.type: failed to query property");
        if (hasType)
        {
            u32 type = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "type", type), "ImageInfo.type must be a number");
            out.Type = static_cast<vk::ImageType>(type);
        }

        // usage (required, numeric)
        bool hasUsage = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "usage", hasUsage),
                     "ImageInfo.usage: failed to query property");
        HS_JS_ASSERT(cx, hasUsage, "ImageInfo.usage is required");
        u32 usage = 0;
        HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "usage", usage), "ImageInfo.usage must be a number");
        out.Usage = static_cast<vk::ImageUsageFlags>(usage);

        return true;
    }

    void Image::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Image::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    Image* Image::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }

        auto* inst = Create(cx, obj);
        return inst;
    }

    Image* Image::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    Image* Image::Create(JSContext* cx, Ref<Render::Image> image)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }

        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;

        inst->GetData()->Native = std::move(image);
        return inst;
    }

    bool Image::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    bool Image::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        if (!args.requireAtLeast(cx, __FUNCTION__, 1)) return false;

        HS_JS_ASSERT(cx, args[0].isObject(), "Image constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Image::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid Image 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        // Parse and validate using helper (enforces required fields)
        Render::ImageInfo info{}; // defaults cover name, extent, mipLevels, layers, type
        HS_JS_ASSERT(cx, ReadImageInfo(cx, options, info), "Invalid Image options");

        auto native = Render::Image::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create Image");

        FromObject(thisObj)->GetData()->Native = std::move(native);

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool Image::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        const auto name = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool Image::JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        const auto extent = self->GetData()->Native->GetExtent();

        // Construct a Vec3 script object and set its value from the native uvec3 extent
        auto* vwrap = UVec3::Create(cx, extent);
        HS_JS_ASSERT(cx, vwrap, "Failed to create Vec3 object");
        JS::RootedObject vobj(cx, UVec3::AsObject(vwrap));
        args.rval().setObject(*vobj);
        return true;
    }

    bool Image::JSGetMipLevels(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native->GetMipLevels()));
        return true;
    }

    bool Image::JSGetLayers(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native->GetLayers()));
        return true;
    }

    bool Image::JSGetFormat(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        args.rval().setNumber(static_cast<u32>(self->GetData()->Native->GetFormat()));
        return true;
    }

    bool Image::JSGetType(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        const auto type = self->GetData()->Native->GetType();
        args.rval().setNumber(static_cast<u32>(type));
        return true;
    }

    bool Image::JSGetUsage(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        args.rval().setNumber(static_cast<u32>(self->GetData()->Native->GetUsage()));
        return true;
    }

    bool Image::JSFuncUpload(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "Image.upload expects one argument (ArrayBuffer/TypedArray)");

        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->Native != nullptr, "Image.native is null");

        // Accept any ArrayBuffer/SharedArrayBuffer or ArrayBufferView (TypedArray/DataView)
        std::span<u8> bytes;
        HS_JS_ASSERT(cx, Script::JSHelper::GetArrayBufferOrViewSpan(cx, args[0], bytes),
                     "Image.upload requires an ArrayBuffer/TypedArray/DataView");

        self->GetData()->Native->Upload(bytes);

        args.rval().setUndefined();
        return true;
    }

    bool Image::JSFuncGenerateMipmaps(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "Image.generateMipmaps expects one argument (CommandBuffer)");

        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Image this object");
        auto* self = FromObject(thisObj);
        HS_JS_ASSERT(cx, self->GetData()->Native != nullptr, "Image.native is null");

        JS::RootedObject cmdObj(cx);
        HS_JS_ASSERT(cx, Script::JSHelper2::ReadArgWrapperObject(cx, args, 0, CommandBuffer::Proto, &cmdObj),
                     "commandBuffer must be a CommandBuffer object");
        auto* cmdData = CommandBuffer::FromObject(cmdObj)->GetData();
        HS_JS_ASSERT(cx, cmdData->Native != nullptr, "CommandBuffer.native is null");

        self->GetData()->Native->GenerateMipmaps(*cmdData->Native);

        args.rval().setUndefined();
        return true;
    }

    void Image::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        using Script::JSHelper;

        // ImageFormat
        JS::RootedObject fmt(cx, JS_NewPlainObject(cx));
        // Common color formats
        JSHelper::SetPropertyUint32(cx, fmt, "eR8G8B8A8Unorm", static_cast<u32>(vk::Format::eR8G8B8A8Unorm));
        JSHelper::SetPropertyUint32(cx, fmt, "eR8G8B8A8Srgb", static_cast<u32>(vk::Format::eR8G8B8A8Srgb));
        JSHelper::SetPropertyUint32(cx, fmt, "eB8G8R8A8Unorm", static_cast<u32>(vk::Format::eB8G8R8A8Unorm));
        JSHelper::SetPropertyUint32(cx, fmt, "eB8G8R8A8Srgb", static_cast<u32>(vk::Format::eB8G8R8A8Srgb));
        JSHelper::SetPropertyUint32(cx, fmt, "eR16G16B16A16Sfloat",
                                    static_cast<u32>(vk::Format::eR16G16B16A16Sfloat));
        JSHelper::SetPropertyUint32(cx, fmt, "eR32G32B32A32Sfloat",
                                    static_cast<u32>(vk::Format::eR32G32B32A32Sfloat));
        // Depth/Stencil formats
        JSHelper::SetPropertyUint32(cx, fmt, "eD16Unorm", static_cast<u32>(vk::Format::eD16Unorm));
        JSHelper::SetPropertyUint32(cx, fmt, "eD24UnormS8Uint", static_cast<u32>(vk::Format::eD24UnormS8Uint));
        JSHelper::SetPropertyUint32(cx, fmt, "eD32Sfloat", static_cast<u32>(vk::Format::eD32Sfloat));
        JSHelper::SetPropertyUint32(cx, fmt, "eD16UnormS8Uint", static_cast<u32>(vk::Format::eD16UnormS8Uint));
        JSHelper::SetPropertyUint32(cx, fmt, "eD32SfloatS8Uint", static_cast<u32>(vk::Format::eD32SfloatS8Uint));
        JSHelper::SetPropertyUint32(cx, fmt, "eS8Uint", static_cast<u32>(vk::Format::eS8Uint));
        JS::RootedValue fmtVal(cx, JS::ObjectValue(*fmt));
        JS_SetProperty(cx, global, "ImageFormat", fmtVal);

        // ImageType
        JS::RootedObject typ(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, typ, "e1D", static_cast<u32>(vk::ImageType::e1D));
        JSHelper::SetPropertyUint32(cx, typ, "e2D", static_cast<u32>(vk::ImageType::e2D));
        JSHelper::SetPropertyUint32(cx, typ, "e3D", static_cast<u32>(vk::ImageType::e3D));
        JS::RootedValue typVal(cx, JS::ObjectValue(*typ));
        JS_SetProperty(cx, global, "ImageType", typVal);

        // ImageUsageFlags (bitmask)
        JS::RootedObject usage(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, usage, "eTransferSrc",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eTransferSrc));
        JSHelper::SetPropertyUint32(cx, usage, "eTransferDst",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eTransferDst));
        JSHelper::SetPropertyUint32(cx, usage, "eSampled", static_cast<u32>(vk::ImageUsageFlagBits::eSampled));
        JSHelper::SetPropertyUint32(cx, usage, "eStorage", static_cast<u32>(vk::ImageUsageFlagBits::eStorage));
        JSHelper::SetPropertyUint32(cx, usage, "eColorAttachment",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eColorAttachment));
        JSHelper::SetPropertyUint32(cx, usage, "eDepthStencilAttachment",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eDepthStencilAttachment));
        JSHelper::SetPropertyUint32(cx, usage, "eTransientAttachment",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eTransientAttachment));
        JSHelper::SetPropertyUint32(cx, usage, "eInputAttachment",
                                    static_cast<u32>(vk::ImageUsageFlagBits::eInputAttachment));
        JS::RootedValue usageVal(cx, JS::ObjectValue(*usage));
        JS_SetProperty(cx, global, "ImageUsageFlags", usageVal);
    }
}
