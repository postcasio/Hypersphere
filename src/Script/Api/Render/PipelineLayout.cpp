#include "PipelineLayout.h"
#include "DescriptorSetLayout.h"
#include "../../JSHelper.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void PipelineLayout::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void PipelineLayout::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        for (auto& h : data->DescriptorSetLayoutsJs)
        {
            JS::TraceEdge(trc, &h, "PipelineLayout::DescriptorSetLayout");
        }
    }

    PipelineLayout* PipelineLayout::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        return inst;
    }

    PipelineLayout* PipelineLayout::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    PipelineLayout* PipelineLayout::Create(JSContext* cx, Ref<Render::PipelineLayout> pl)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = std::move(pl);
        return inst;
    }

    bool PipelineLayout::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadPushConstantRanges(JSContext* cx, JS::HandleObject arrObj,
                                       std::vector<Render::PipelineLayoutPushConstantRangeInfo>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arrObj, len), "pushConstantRanges must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arrObj, i, &v), "Failed reading pushConstantRanges[%u]",
                         i);
            HS_JS_ASSERT(cx, v.isObject(), "pushConstantRanges[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());

            bool hasStages = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "stages", hasStages),
                         "pushConstantRanges[%u].stages query failed", i);
            HS_JS_ASSERT(cx, hasStages, "pushConstantRanges[%u].stages is required", i);
            u32 stages = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "stages", stages),
                         "pushConstantRanges[%u].stages must be a number", i);

            u32 offset = 0;
            JSHelper::GetPropertyUint32(cx, o, "offset", offset);

            bool hasSize = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, o, "size", hasSize), "pushConstantRanges[%u].size query failed",
                         i);
            HS_JS_ASSERT(cx, hasSize, "pushConstantRanges[%u].size is required", i);
            u32 size = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, o, "size", size),
                         "pushConstantRanges[%u].size must be a number", i);

            Render::PipelineLayoutPushConstantRangeInfo r{};
            r.Stages = static_cast<vk::ShaderStageFlags>(stages);
            r.Offset = offset;
            r.Size = size;
            out.emplace_back(r);
        }
        return true;
    }

    static bool ReadDescriptorSetLayouts(JSContext* cx, JS::HandleObject arrObj,
                                         std::vector<Ref<Render::DescriptorSetLayout>>& outNative,
                                         std::vector<JS::Heap<JSObject*>>& outJs)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arrObj, len), "descriptorSetLayouts must be an array");
        outNative.reserve(len);
        outJs.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arrObj, i, &v),
                         "Failed reading descriptorSetLayouts[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "descriptorSetLayouts[%u] must be an object", i);
            JS::RootedObject o(cx, &v.toObject());
            auto* wrap = DescriptorSetLayout::FromObject(o);
            HS_JS_ASSERT(cx, wrap && wrap->GetData() && wrap->GetData()->Native,
                         "descriptorSetLayouts[%u]: invalid DescriptorSetLayout", i);
            outNative.emplace_back(wrap->GetData()->Native);
            outJs.emplace_back(JS::Heap<JSObject*>{o.get()});
        }
        return true;
    }

    bool PipelineLayout::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1),
                     "PipelineLayout constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "PipelineLayout constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &PipelineLayout::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid PipelineLayout 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        // name (optional)
        std::string name;
        JSHelper::GetPropertyString(cx, options, "name", name);

        // descriptorSetLayouts (required)
        bool hasDsl = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "descriptorSetLayouts", hasDsl),
                     "PipelineLayout.descriptorSetLayouts: query failed");
        HS_JS_ASSERT(cx, hasDsl, "PipelineLayout.descriptorSetLayouts is required");
        JS::RootedObject dslArr(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "descriptorSetLayouts", &dslArr),
                     "PipelineLayout.descriptorSetLayouts must be an array");
        std::vector<Ref<Render::DescriptorSetLayout>> nativeDsl;
        std::vector<JS::Heap<JSObject*>> dslJs;
        HS_JS_ASSERT(cx, ReadDescriptorSetLayouts(cx, dslArr, nativeDsl, dslJs),
                     "Invalid PipelineLayout.descriptorSetLayouts");

        // pushConstantRanges (optional, defaults to empty)
        std::vector<Render::PipelineLayoutPushConstantRangeInfo> ranges;
        bool hasRanges = false;
        if (JSHelper::HasProperty(cx, options, "pushConstantRanges", hasRanges) && hasRanges)
        {
            JS::RootedObject rangesArr(cx);
            HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "pushConstantRanges", &rangesArr),
                         "PipelineLayout.pushConstantRanges must be an array");
            HS_JS_ASSERT(cx, ReadPushConstantRanges(cx, rangesArr, ranges),
                         "Invalid PipelineLayout.pushConstantRanges");
        }

        // flags (optional)
        u32 flags = 0;
        JSHelper::GetPropertyUint32(cx, options, "flags", flags);

        Render::PipelineLayoutInfo info{};
        info.Name = name;
        info.Flags = static_cast<vk::PipelineLayoutCreateFlags>(flags);
        info.DescriptorSetLayouts = std::move(nativeDsl);
        info.PushConstantRanges = ranges;

        auto native = Render::PipelineLayout::Create(info);
        HS_JS_ASSERT(cx, native != nullptr, "Failed to create PipelineLayout");

        auto* self = FromObject(thisObj);
        self->GetData()->Native = std::move(native);
        self->GetData()->DescriptorSetLayoutsJs = std::move(dslJs);

        args.rval().setObject(*thisObj);
        return true;
    }

    // Getters
    bool PipelineLayout::JSGetName(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid PipelineLayout this object");
        const auto& name = FromObject(thisObj)->GetData()->Native->GetName();
        JS::RootedString jsstr(cx, JS_NewStringCopyN(cx, name.c_str(), name.size()));
        args.rval().setString(jsstr);
        return true;
    }

    bool PipelineLayout::JSGetDescriptorSetLayouts(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid PipelineLayout this object");
        const auto& dsl = FromObject(thisObj)->GetData()->DescriptorSetLayoutsJs;
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, dsl.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create descriptorSetLayouts array");
        for (u32 i = 0; i < dsl.size(); ++i)
        {
            JS::RootedValue v(cx, JS::ObjectValue(*dsl[i]));
            JS_DefineElement(cx, arr, i, v, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    bool PipelineLayout::JSGetPushConstantRanges(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid PipelineLayout this object");
        auto* data = FromObject(thisObj)->GetData();
        const auto& ranges = data->Native->GetPushConstantRanges();
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, ranges.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create pushConstantRanges array");
        for (u32 i = 0; i < ranges.size(); ++i)
        {
            const auto& r = ranges[i];
            JS::RootedObject o(cx, JS_NewPlainObject(cx));
            JSHelper::SetPropertyUint32(cx, o, "stages", static_cast<u32>(r.Stages));
            JSHelper::SetPropertyUint32(cx, o, "offset", r.Offset);
            JSHelper::SetPropertyUint32(cx, o, "size", r.Size);
            JS::RootedValue ov(cx, JS::ObjectValue(*o));
            JS_DefineElement(cx, arr, i, ov, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    void PipelineLayout::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose PipelineLayoutCreateFlags (currently none specific; provide eNone)
        JS::RootedObject flags(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, flags, "eNone", 0u);
        JS::RootedValue flagsVal(cx, JS::ObjectValue(*flags));
        JS_SetProperty(cx, global, "PipelineLayoutCreateFlags", flagsVal);
    }
}
