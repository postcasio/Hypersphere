#include "VertexBufferLayout.h"
#include "../../JSHelper.h"
#include <js/Array.h>

namespace HS::Script::Api
{
    using Script::JSHelper;

    void VertexBufferLayout::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void VertexBufferLayout::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
    }

    VertexBufferLayout* VertexBufferLayout::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        return inst;
    }

    VertexBufferLayout* VertexBufferLayout::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    VertexBufferLayout* VertexBufferLayout::Create(JSContext* cx, const Render::VertexBufferLayout& native)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj)
        {
            return nullptr;
        }
        auto* inst = Create(cx, obj);
        if (!inst) return nullptr;
        inst->GetData()->Native = native;
        return inst;
    }

    bool VertexBufferLayout::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{Render::VertexBufferLayout{std::initializer_list<Render::VertexBufferElement>{}}};
        FromObject(obj)->SetData(data);
        return true;
    }

    static bool ReadElements(JSContext* cx, JS::HandleObject arrObj, std::vector<Render::VertexBufferElement>& out)
    {
        u32 len = 0;
        HS_JS_ASSERT(cx, JSHelper::GetArrayLength(cx, arrObj, len), "elements must be an array");
        out.reserve(len);
        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue v(cx);
            HS_JS_ASSERT(cx, JSHelper::GetArrayElementValue(cx, arrObj, i, &v), "Failed reading elements[%u]", i);
            HS_JS_ASSERT(cx, v.isObject(), "elements[%u] must be an object", i);
            JS::RootedObject eo(cx, &v.toObject());

            bool hasType = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, eo, "type", hasType), "elements[%u].type query failed", i);
            HS_JS_ASSERT(cx, hasType, "elements[%u].type is required", i);
            u32 type = 0;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyUint32(cx, eo, "type", type), "elements[%u].type must be a number",
                         i);

            bool hasName = false;
            HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, eo, "name", hasName), "elements[%u].name query failed", i);
            HS_JS_ASSERT(cx, hasName, "elements[%u].name is required", i);
            std::string name;
            HS_JS_ASSERT(cx, JSHelper::GetPropertyString(cx, eo, "name", name), "elements[%u].name must be a string",
                         i);

            out.emplace_back(static_cast<Render::VertexElementDataType>(type), name);
        }
        return true;
    }

    bool VertexBufferLayout::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        HS_JS_ASSERT(cx, args.requireAtLeast(cx, __FUNCTION__, 1),
                     "VertexBufferLayout constructor expects an options object");
        HS_JS_ASSERT(cx, args[0].isObject(), "VertexBufferLayout constructor expects an options object");

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &VertexBufferLayout::Clasp, args))));
        HS_JS_ASSERT(cx, thisObj, "Invalid VertexBufferLayout 'this' object");

        JS::RootedObject options(cx, &args[0].toObject());

        // elements (required)
        bool hasElems = false;
        HS_JS_ASSERT(cx, JSHelper::HasProperty(cx, options, "elements", hasElems),
                     "VertexBufferLayout.elements query failed");
        HS_JS_ASSERT(cx, hasElems, "VertexBufferLayout.elements is required");
        JS::RootedObject arr(cx);
        HS_JS_ASSERT(cx, JSHelper::GetPropertyArray(cx, options, "elements", &arr),
                     "VertexBufferLayout.elements must be an array");
        std::vector<Render::VertexBufferElement> elems;
        HS_JS_ASSERT(cx, ReadElements(cx, arr, elems), "Invalid VertexBufferLayout.elements");

        Render::VertexBufferLayout native{elems};
        auto* self = FromObject(thisObj);
        self->GetData()->Native = native;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool VertexBufferLayout::JSGetStride(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid VertexBufferLayout this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native.GetStride()));
        return true;
    }

    bool VertexBufferLayout::JSGetElements(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid VertexBufferLayout this object");
        auto* self = FromObject(thisObj);
        const auto& elements = self->GetData()->Native.GetElements();
        JS::RootedObject arr(cx, JS::NewArrayObject(cx, elements.size()));
        HS_JS_ASSERT(cx, arr, "Failed to create elements array");
        for (u32 i = 0; i < elements.size(); ++i)
        {
            const auto& e = elements[i];
            JS::RootedObject o(cx, JS_NewPlainObject(cx));
            JSHelper::SetPropertyUint32(cx, o, "type", static_cast<u32>(e.Type));
            JSHelper::SetPropertyString(cx, o, "name", e.Name);
            JSHelper::SetPropertyUint32(cx, o, "size", e.Size);
            JSHelper::SetPropertyUint32(cx, o, "offset", e.Offset);
            JS::RootedValue ov(cx, JS::ObjectValue(*o));
            JS_DefineElement(cx, arr, i, ov, JSPROP_ENUMERATE);
        }
        args.rval().setObject(*arr);
        return true;
    }

    bool VertexBufferLayout::JSGetFloatCount(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid VertexBufferLayout this object");
        auto* self = FromObject(thisObj);
        args.rval().setInt32(static_cast<i32>(self->GetData()->Native.GetFloatCount()));
        return true;
    }

    void VertexBufferLayout::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose VertexElementDataType enum
        JS::RootedObject ved(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyUint32(cx, ved, "Float", static_cast<u32>(Render::VertexElementDataType::Float));
        JSHelper::SetPropertyUint32(cx, ved, "Float2",
                                    static_cast<u32>(Render::VertexElementDataType::Float2));
        JSHelper::SetPropertyUint32(cx, ved, "Float3",
                                    static_cast<u32>(Render::VertexElementDataType::Float3));
        JS::RootedValue vedVal(cx, JS::ObjectValue(*ved));
        JS_SetProperty(cx, global, "VertexElementDataType", vedVal);
    }
}
