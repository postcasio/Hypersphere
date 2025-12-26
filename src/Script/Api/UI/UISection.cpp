#include "UISection.h"
#include <imgui.h>
#include <js/Array.h>
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UISection::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        UIContainer::Finalize(gcx, obj);
    }

    void UISection::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    UISection* UISection::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UISection* UISection::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UISection::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UISection::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UISection::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UISection this object");
            return false;
        }

        // accept optional children in options
        if (argc > 0 && args.get(0).isObject())
        {
            JS::RootedObject opts(cx, &args.get(0).toObject());
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UISection: 'children' must be an Array if provided");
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

    bool UISection::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UISection this object");
            return false;
        }

        // Get padding from ImGui style
        ImVec2 pad = ImGui::GetStyle().FramePadding;
        pad.x *= 2.0f;
        pad.y *= 2.0f;

        // Save current cursor screen position
        ImVec2 cursor = ImGui::GetCursorScreenPos();

        // Create initial padding before children
        ImGui::SetCursorScreenPos(ImVec2(cursor.x + pad.x, cursor.y + pad.y));

        // Explicitly iterate children from the UIContainer private data and render each with padding
        auto* containerData = UIContainer::FromObject(thisObj)->GetData();
        JS::RootedObject childrenObj(cx, containerData->Children);

        u32 len = 0;
        if (!JS::GetArrayLength(cx, childrenObj, &len))
        {
            // If we couldn't get length, behave like before: leave undefined
            args.rval().setUndefined();
            return true;
        }

        for (u32 i = 0; i < len; ++i)
        {
            JS::RootedValue elem(cx);
            if (!JS_GetElement(cx, childrenObj, i, &elem)) continue;
            if (!elem.isObject()) continue;
            JS::RootedObject childObj(cx, &elem.toObject());

            // Call child's render method
            JS::RootedValue rval(cx);
            JS::RootedValueArray<0> argv(cx);
            if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
            {
                return false;
            }

            // After rendering a child, reset X to left padding
            ImGui::SetCursorScreenPos(ImVec2(cursor.x + pad.x, ImGui::GetCursorScreenPos().y));
        }

        // Ensure final cursor X is reset to container left and advance by bottom padding (already applied after last child above,
        // but keep consistent with previous behavior)
        ImGui::SetCursorScreenPos(ImVec2(cursor.x, ImGui::GetCursorScreenPos().y + pad.y));

        ImGui::Dummy({0, 0});

        args.rval().setUndefined();
        return true;
    }

    void UISection::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
