// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/UI/UIHorizontalContainer.cpp

#include "UIHorizontalContainer.h"

#include <imgui.h>
#include <js/Array.h>

#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIHorizontalContainer::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIHorizontalContainer::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    bool UIHorizontalContainer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        data->Id.clear();
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIHorizontalContainer* UIHorizontalContainer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    UIHorizontalContainer* UIHorizontalContainer::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool UIHorizontalContainer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIHorizontalContainer::Clasp, args))));

        // If the caller passed an options object, accept optional properties
        if (argc > 0 && args.get(0).isObject())
        {
            JS::RootedObject opts(cx, &args.get(0).toObject());

            // optional `id` string
            auto* data = FromObject(thisObj)->GetData();
            if (!JSHelper2::ReadPropOptionalString(cx, opts, "id", data->Id))
            {
                JS_ReportErrorUTF8(cx, "UIHorizontalContainer: 'id' must be a string if provided");
                return false;
            }

            // optional `children` array
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIHorizontalContainer: 'children' must be an Array if provided");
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

    bool UIHorizontalContainer::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        JS::RootedString str(cx, JS_NewStringCopyZ(cx, data->Id.c_str()));
        if (!str) return false;
        args.rval().setString(str);
        return true;
    }

    bool UIHorizontalContainer::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIHorizontalContainer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        auto* cdata = UIContainer::FromObject(thisObj)->GetData();
        JS::RootedObject childrenObj(cx, cdata->Children);

        uint32_t len = 0;
        if (!childrenObj || !JS::GetArrayLength(cx, childrenObj, &len))
        {
            args.rval().setUndefined();
            return true;
        }

        ImGui::AlignTextToFramePadding();

        if (!data->Id.empty())
        {
            ImGui::PushID(data->Id.c_str());
        }

        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 0));

        for (uint32_t i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, i, &elem)) continue;
            if (!elem.isObject()) continue;
            JS::RootedObject childObj(cx, &elem.toObject());

            JS::RootedValueArray<0> argv(cx);
            JS::RootedValue rval(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                ImGui::PopStyleVar();
                if (!data->Id.empty()) ImGui::PopID();
                return false;
            }

            // Place next widget on the same line if there is another child
            if (i + 1 < len)
            {
                ImGui::SameLine();
            }
        }

        ImGui::PopStyleVar();

        if (!data->Id.empty())
        {
            ImGui::PopID();
        }

        args.rval().setUndefined();
        return true;
    }

    void UIHorizontalContainer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties,
                                   Methods, StaticProperties, StaticMethods)};
    }
}
