#include "DescriptorSetLayout.h"
#include "../../JSHelper.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void DescriptorSetLayout::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void DescriptorSetLayout::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    DescriptorSetLayout* DescriptorSetLayout::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    DescriptorSetLayout* DescriptorSetLayout::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    DescriptorSetLayout* DescriptorSetLayout::Create(JSContext* cx, Ref<Render::DescriptorSetLayout> dsl)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(dsl);
        return inst;
    }

    bool DescriptorSetLayout::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    // Read JS array of bindings into vector<vk::DescriptorSetLayoutBinding>
    // Each binding is an object with fields:
    //  - binding (uint32, required)
    //  - descriptorType (uint32, required) // vk::DescriptorType
    //  - descriptorCount (uint32, optional, default 1)
    //  - stageFlags (uint32, required) // vk::ShaderStageFlags bitmask
    //  - immutableSamplers (array of uint32 length descriptorCount) [ignored for now]
    static bool ReadBindings(JSContext* cx, JS::HandleObject arrObj, std::vector<vk::DescriptorSetLayoutBinding>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arrObj, len), "bindings must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arrObj, i, &v), "Failed reading bindings[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "bindings[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            // binding
            bool hasBinding = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "binding", hasBinding), "bindings[%u].binding query failed", i);
            HS_JS_ASSERT(cx, hasBinding, "bindings[%u].binding is required", i);
            u32 binding = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "binding", binding), "bindings[%u].binding must be a number", i);

            // descriptorType
            bool hasType = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "descriptorType", hasType), "bindings[%u].descriptorType query failed", i);
            HS_JS_ASSERT(cx, hasType, "bindings[%u].descriptorType is required", i);
            u32 type = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "descriptorType", type), "bindings[%u].descriptorType must be a number", i);

            // descriptorCount (default 1)
            u32 count = 1;
            JSHelper::GetPropertyUint32(cx, o, "descriptorCount", count);

            // stageFlags
            bool hasStages = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "stageFlags", hasStages), "bindings[%u].stageFlags query failed", i);
            HS_JS_ASSERT(cx, hasStages, "bindings[%u].stageFlags is required", i);
            u32 stages = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "stageFlags", stages), "bindings[%u].stageFlags must be a number", i);

            vk::DescriptorSetLayoutBinding b{};
            b.binding = binding;
            b.descriptorType = static_cast<vk::DescriptorType>(type);
            b.descriptorCount = count;
            b.stageFlags = static_cast<vk::ShaderStageFlags>(stages);

            // immutableSamplers omitted (engine doesn't use it presently)

            out.emplace_back(b);
        }
        return true;
    }

    bool DescriptorSetLayout::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1), "DescriptorSetLayout constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "DescriptorSetLayout constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &DescriptorSetLayout::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid DescriptorSetLayout 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);

        // bindings (required)
        bool hasBindings = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "bindings", hasBindings), "DescriptorSetLayout.bindings: failed to query");
        HS_JS_ASSERT(cx, hasBindings, "DescriptorSetLayout.bindings is required");
        JS::RootedObject bindings(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "bindings", &bindings), "DescriptorSetLayout.bindings must be an array");
        std::vector<vk::DescriptorSetLayoutBinding> nativeBindings;
        HS_JS_ASSERT(cx, ReadBindings(cx, bindings, nativeBindings), "Invalid DescriptorSetLayout.bindings");

        Render::DescriptorSetLayoutInfo info{};
        info.Name = name;
        info.Bindings = std::move(nativeBindings);

        auto native = Render::DescriptorSetLayout::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create DescriptorSetLayout");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool DescriptorSetLayout::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid DescriptorSetLayout this object");
        const auto& name = FromObject(thisObj)->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool DescriptorSetLayout::JSGetBindings(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid DescriptorSetLayout this object");
        const auto& bindings = FromObject(thisObj)->GetData()->Native->GetBindings();

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, bindings.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create bindings array");
        for (u32 i = 0; i < bindings.size(); ++i)
        {
            const auto& b = bindings[i];
            JS::RootedObject o(cx, JS_NewPlainObject(cx));
            JSHelper::SetPropertyUint32(cx, o, "binding", b.binding);
            JSHelper::SetPropertyUint32(cx, o, "descriptorType", static_cast<u32>(b.descriptorType));
            JSHelper::SetPropertyUint32(cx, o, "descriptorCount", b.descriptorCount);
            JSHelper::SetPropertyUint32(cx, o, "stageFlags", static_cast<u32>(b.stageFlags));
            JS::RootedValue ov(cx, JS::ObjectValue(*o));
            JS_DefineElement(cx, arr, i, ov, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    bool DescriptorSetLayout::JSGetBindingCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid DescriptorSetLayout this object");
        args.rval().setInt32(static_cast<i32>(FromObject(thisObj)->GetData()->Native->GetBindingCount()));
        return true;
    }

    void DescriptorSetLayout::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods)};

        // Expose enums for DescriptorType and ShaderStageFlagBits
        JS::RootedObject dt(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, dt, "eSampler", static_cast<u32>(vk::DescriptorType::eSampler));
        JSHelper::SetPropertyUint32(cx, dt, "eCombinedImageSampler", static_cast<u32>(vk::DescriptorType::eCombinedImageSampler));
        JSHelper::SetPropertyUint32(cx, dt, "eSampledImage", static_cast<u32>(vk::DescriptorType::eSampledImage));
        JSHelper::SetPropertyUint32(cx, dt, "eStorageImage", static_cast<u32>(vk::DescriptorType::eStorageImage));
        JSHelper::SetPropertyUint32(cx, dt, "eUniformTexelBuffer", static_cast<u32>(vk::DescriptorType::eUniformTexelBuffer));
        JSHelper::SetPropertyUint32(cx, dt, "eStorageTexelBuffer", static_cast<u32>(vk::DescriptorType::eStorageTexelBuffer));
        JSHelper::SetPropertyUint32(cx, dt, "eUniformBuffer", static_cast<u32>(vk::DescriptorType::eUniformBuffer));
        JSHelper::SetPropertyUint32(cx, dt, "eStorageBuffer", static_cast<u32>(vk::DescriptorType::eStorageBuffer));
        JSHelper::SetPropertyUint32(cx, dt, "eUniformBufferDynamic", static_cast<u32>(vk::DescriptorType::eUniformBufferDynamic));
        JSHelper::SetPropertyUint32(cx, dt, "eStorageBufferDynamic", static_cast<u32>(vk::DescriptorType::eStorageBufferDynamic));
        JSHelper::SetPropertyUint32(cx, dt, "eInputAttachment", static_cast<u32>(vk::DescriptorType::eInputAttachment));
        JS::RootedValue dtVal(cx, JS::ObjectValue(*dt));
        JS_SetProperty(cx, global, "DescriptorType", dtVal);

        JS::RootedObject stage(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, stage, "eVertex", static_cast<u32>(vk::ShaderStageFlagBits::eVertex));
        JSHelper::SetPropertyUint32(cx, stage, "eTessellationControl", static_cast<u32>(vk::ShaderStageFlagBits::eTessellationControl));
        JSHelper::SetPropertyUint32(cx, stage, "eTessellationEvaluation", static_cast<u32>(vk::ShaderStageFlagBits::eTessellationEvaluation));
        JSHelper::SetPropertyUint32(cx, stage, "eGeometry", static_cast<u32>(vk::ShaderStageFlagBits::eGeometry));
        JSHelper::SetPropertyUint32(cx, stage, "eFragment", static_cast<u32>(vk::ShaderStageFlagBits::eFragment));
        JSHelper::SetPropertyUint32(cx, stage, "eCompute", static_cast<u32>(vk::ShaderStageFlagBits::eCompute));
        JSHelper::SetPropertyUint32(cx, stage, "eAllGraphics", static_cast<u32>(vk::ShaderStageFlagBits::eAllGraphics));
        JSHelper::SetPropertyUint32(cx, stage, "eAll", static_cast<u32>(vk::ShaderStageFlagBits::eAll));
        JS::RootedValue stageVal(cx, JS::ObjectValue(*stage));
        JS_SetProperty(cx, global, "ShaderStage", stageVal);
    }
}
