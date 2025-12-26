#include "UIContainer.h"
#include <js/Array.h>
#include <vector>
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIContainer::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIContainer::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Children)
        {
            JS::TraceEdge(trc, &data->Children, "Container::Children");
        }
    }

    bool UIContainer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);

        JS::RootedObject arr(cx, JS::NewArrayObject(cx, 0));

        data->Children = JS::Heap<JSObject*>{arr.get()};

        return UIWidget::InitPrivateData(cx, obj);
    }


    UIContainer* UIContainer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    UIContainer* UIContainer::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    bool UIContainer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIContainer::Clasp, args))));

        // If the caller passed an options object, accept an optional `children` array property
        if (argc > 0 && args.get(0).isObject())
        {
            JS::RootedObject opts(cx, &args.get(0).toObject());
            JS::Heap<JSObject*> childrenHeap{nullptr};
            // ReadPropOptionalArray will leave childrenHeap as null if the property is absent.
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIContainer: 'children' must be an Array if provided");
                return false;
            }

            if (childrenHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->Children = JS::Heap<JSObject*>{childrenHeap};
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIContainer::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid Container this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject childrenObj(cx, data->Children);
        u32 len = 0;
        if (!JS::GetArrayLength(cx, childrenObj, &len))
        {
            JS_ReportErrorUTF8(cx, "UIContainer: 'children' must be an Array");
        }

        // Create a native vector and copy elements (shallow copy of JS values)
        std::vector<JS::Heap<JS::Value>> tempVec;
        tempVec.reserve(len);

        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, i, &elem))
            {
                tempVec.emplace_back(JS::UndefinedValue());
            }
            else
            {
                tempVec.emplace_back(elem);
            }
        }

        // Iterate the native vector so modifications to the original children don't affect us
        for (u32 i = 0; i < tempVec.size(); ++i)
        {
            JS::Heap<JS::Value>& hv = tempVec[i];
            JS::RootedValue elem(cx, hv);
            if (!elem.isObject()) continue;

            JS::RootedObject childObj(cx, &elem.toObject());
            JS::RootedValue rval(cx);
            JS::RootedValueArray<0> argv(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                return false;
            }
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIContainer::JSGetChildren(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setObject(*data->Children);
        return true;
    }

    bool UIContainer::JSSetChildren(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject v(cx);

        if (!JSHelper2::ReadArgArray(cx, args, 0, &v))
        {
            JS_ReportErrorUTF8(cx, "children must be an Array");
            return false;
        }

        data->Children = JS::Heap<JSObject*>{v};

        args.rval().setUndefined();
        return true;
    }

    void UIContainer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
