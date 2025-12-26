#include "UIRow.h"

#include "../../../ThirdParty/ImGui.h"
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIRow::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIRow::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    bool UIRow::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIRow* UIRow::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIRow* UIRow::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool UIRow::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIRow::Clasp, args))));

        // optional children
        if (argc > 0 && args.get(0).isObject())
        {
            JS::RootedObject opts(cx, &args.get(0).toObject());
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIRow: 'children' must be an Array if provided");
                return false;
            }

            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIRow::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIRow this object");
            return false;
        }

        int rowIndex = 0;
        if (argc > 0)
        {
            if (!JSHelper2::ReadArgInt32(cx, args, 0, rowIndex))
            {
                JS_ReportErrorUTF8(cx, "rowIndex must be an integer");
                return false;
            }
        }

        ImGui::TableNextRow();

        auto* cdata = UIContainer::FromObject(thisObj)->GetData();
        JS::RootedObject childrenObj(cx, cdata->Children);

        uint32_t len = 0;
        if (!childrenObj || !JS::GetArrayLength(cx, childrenObj, &len))
        {
            args.rval().setUndefined();
            return true;
        }

        for (uint32_t colIndex = 0; colIndex < len; ++colIndex)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, colIndex, &elem)) continue;
            if (!elem.isObject()) continue;
            JS::RootedObject childObj(cx, &elem.toObject());

            JS::RootedValueArray<2> argv(cx);
            JS::RootedValue colVal(cx);
            colVal.setInt32(static_cast<int32_t>(colIndex));
            argv[0].set(colVal);
            JS::RootedValue rowVal(cx);
            rowVal.setInt32(rowIndex);
            argv[1].set(rowVal);

            JS::RootedValue rval(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                return false;
            }
        }

        args.rval().setUndefined();
        return true;
    }

    void UIRow::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                                   Methods, StaticProperties, StaticMethods)};
    }
}
