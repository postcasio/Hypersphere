#include "Sampler.h"
#include "../../JSHelper.h"

namespace HS::Script::Api
{
    using Script::JSHelper;

    void Sampler::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void Sampler::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    Sampler* Sampler::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        return inst;
    }

    Sampler* Sampler::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Sampler* Sampler::Create(JSContext* cx, Ref<Render::Sampler> sampler)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(sampler);
        return inst;
    }

    bool Sampler::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadSamplerInfo(JSContext* cx, JS::HandleObject obj, Render::SamplerInfo& out)
    {
        // name (optional)
        std::string name;
        if (JSHelper::GetPropertyString(cx, obj, "name", name))
        {
            out.Name = name;
        }

        // flags (optional)
        bool hasFlags = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, obj, "flags", hasFlags), "Sampler.flags: failed to query property");
        if (hasFlags)
        {
            u32 flags = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, obj, "flags", flags), "Sampler.flags must be a number");
            out.Flags = static_cast<vk::SamplerCreateFlags>(flags);
        }

        // magFilter (optional)
        u32 magFilter = static_cast<u32>(vk::Filter::eLinear);
        if (JSHelper::GetPropertyUint32(cx, obj, "magFilter", magFilter))
            out.MagFilter = static_cast<vk::Filter>(magFilter);

        // minFilter (optional)
        u32 minFilter = static_cast<u32>(vk::Filter::eLinear);
        if (JSHelper::GetPropertyUint32(cx, obj, "minFilter", minFilter))
            out.MinFilter = static_cast<vk::Filter>(minFilter);

        // mipmapMode (optional)
        u32 mipmapMode = static_cast<u32>(vk::SamplerMipmapMode::eLinear);
        if (JSHelper::GetPropertyUint32(cx, obj, "mipmapMode", mipmapMode))
            out.MipmapMode = static_cast<vk::SamplerMipmapMode>(mipmapMode);

        // addressModeU/V/W (optionals)
        u32 amu = static_cast<u32>(vk::SamplerAddressMode::eRepeat);
        if (JSHelper::GetPropertyUint32(cx, obj, "addressModeU", amu))
            out.AddressModeU = static_cast<vk::SamplerAddressMode>(amu);
        u32 amv = static_cast<u32>(vk::SamplerAddressMode::eRepeat);
        if (JSHelper::GetPropertyUint32(cx, obj, "addressModeV", amv))
            out.AddressModeV = static_cast<vk::SamplerAddressMode>(amv);
        u32 amw = static_cast<u32>(vk::SamplerAddressMode::eRepeat);
        if (JSHelper::GetPropertyUint32(cx, obj, "addressModeW", amw))
            out.AddressModeW = static_cast<vk::SamplerAddressMode>(amw);

        // mipLodBias (optional)
        f64 mipLodBias = 0.0;
        if (JSHelper::GetPropertyDouble(cx, obj, "mipLodBias", mipLodBias))
            out.MipLodBias = static_cast<f32>(
                mipLodBias);

        // anisotropyEnable / maxAnisotropy (optionals)
        bool anisoEnable = true;
        if (JSHelper::GetPropertyBool(cx, obj, "anisotropyEnable", anisoEnable)) out.AnisotropyEnabled = anisoEnable;
        f64 maxAniso = 8.0;
        if (JSHelper::GetPropertyDouble(cx, obj, "maxAnisotropy", maxAniso))
            out.MaxAnisotropy = static_cast<f32>(
                maxAniso);

        // compareEnable / compareOp (optionals)
        bool compareEnable = false;
        if (JSHelper::GetPropertyBool(cx, obj, "compareEnable", compareEnable)) out.CompareEnable = compareEnable;
        u32 compareOp = static_cast<u32>(vk::CompareOp::eAlways);
        if (JSHelper::GetPropertyUint32(cx, obj, "compareOp", compareOp))
            out.CompareOp = static_cast<vk::CompareOp>(
                compareOp);

        // minLod / maxLod (optionals)
        f64 minLod = 0.0;
        if (JSHelper::GetPropertyDouble(cx, obj, "minLod", minLod)) out.MinLod = static_cast<f32>(minLod);
        f64 maxLod = 1.0;
        if (JSHelper::GetPropertyDouble(cx, obj, "maxLod", maxLod)) out.MaxLod = static_cast<f32>(maxLod);

        // borderColor (optional)
        u32 border = static_cast<u32>(vk::BorderColor::eIntOpaqueBlack);
        if (JSHelper::GetPropertyUint32(cx, obj, "borderColor", border))
            out.BorderColor = static_cast<vk::BorderColor>(
                border);

        // unnormalizedCoordinates (optional)
        bool unnorm = false;
        if (JSHelper::GetPropertyBool(cx, obj, "unnormalizedCoordinates", unnorm)) out.UnnormalizedCoordinates = unnorm;

        return true;
    }

    bool Sampler::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "Sampler constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "Sampler constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Sampler::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid Sampler 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());
        Render::SamplerInfo info{};
        HS_JS_ASSERT(cx, ReadSamplerInfo(cx, options, info), "Invalid Sampler options");

        auto native = Render::Sampler::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create Sampler");

        FromObject(thisObj)->GetData()->Native = std::move(native);
        args.rval().setObject(*thisObj);
        return true;
    }

    bool Sampler::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid Sampler this object");
        auto* self = FromObject(thisObj);
        const auto name = self->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    void Sampler::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose enums used for sampler creation
        // Filter
        JS::RootedObject filter(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, filter, "eNearest", static_cast<u32>(vk::Filter::eNearest));
        JSHelper::SetPropertyUint32(cx, filter, "eLinear", static_cast<u32>(vk::Filter::eLinear));
        JS::RootedValue filterVal(cx, JS::ObjectValue(*filter));
        JS_SetProperty(cx, global, "Filter", filterVal);

        // SamplerMipmapMode
        JS::RootedObject mip(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, mip, "eNearest", static_cast<u32>(vk::SamplerMipmapMode::eNearest));
        JSHelper::SetPropertyUint32(cx, mip, "eLinear", static_cast<u32>(vk::SamplerMipmapMode::eLinear));
        JS::RootedValue mipVal(cx, JS::ObjectValue(*mip));
        JS_SetProperty(cx, global, "SamplerMipmapMode", mipVal);

        // SamplerAddressMode
        JS::RootedObject addr(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, addr, "eRepeat", static_cast<u32>(vk::SamplerAddressMode::eRepeat));
        JSHelper::SetPropertyUint32(cx, addr, "eMirroredRepeat",
                                    static_cast<u32>(vk::SamplerAddressMode::eMirroredRepeat));
        JSHelper::SetPropertyUint32(cx, addr, "eClampToEdge",
                                    static_cast<u32>(vk::SamplerAddressMode::eClampToEdge));
        JSHelper::SetPropertyUint32(cx, addr, "eClampToBorder",
                                    static_cast<u32>(vk::SamplerAddressMode::eClampToBorder));
        JSHelper::SetPropertyUint32(cx, addr, "eMirrorClampToEdge",
                                    static_cast<u32>(vk::SamplerAddressMode::eMirrorClampToEdge));
        JS::RootedValue addrVal(cx, JS::ObjectValue(*addr));
        JS_SetProperty(cx, global, "SamplerAddressMode", addrVal);

        // BorderColor
        JS::RootedObject bc(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, bc, "eFloatTransparentBlack",
                                    static_cast<u32>(vk::BorderColor::eFloatTransparentBlack));
        JSHelper::SetPropertyUint32(cx, bc, "eIntTransparentBlack",
                                    static_cast<u32>(vk::BorderColor::eIntTransparentBlack));
        JSHelper::SetPropertyUint32(cx, bc, "eFloatOpaqueBlack",
                                    static_cast<u32>(vk::BorderColor::eFloatOpaqueBlack));
        JSHelper::SetPropertyUint32(cx, bc, "eIntOpaqueBlack", static_cast<u32>(vk::BorderColor::eIntOpaqueBlack));
        JSHelper::SetPropertyUint32(cx, bc, "eFloatOpaqueWhite",
                                    static_cast<u32>(vk::BorderColor::eFloatOpaqueWhite));
        JSHelper::SetPropertyUint32(cx, bc, "eIntOpaqueWhite", static_cast<u32>(vk::BorderColor::eIntOpaqueWhite));
        JS::RootedValue bcVal(cx, JS::ObjectValue(*bc));
        JS_SetProperty(cx, global, "BorderColor", bcVal);
    }
}
