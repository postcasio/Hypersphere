#include "UIMenuBar.h"
#include <imgui.h>
#include <js/Array.h>
#include <js/RootingAPI.h>
#include <js/Conversions.h>
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIMenuBar::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIMenuBar::Trace(JSTracer* trc, JSObject* obj)
    {
        UIContainer::Trace(trc, obj);
    }

    UIMenuBar* UIMenuBar::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIMenuBar* UIMenuBar::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIMenuBar::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UIMenuBar::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIMenuBar::Clasp, args))));

        if (argc > 0)
        {
            // accept optional options object
            JS::RootedValue v(cx, args.get(0));
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());

                // children
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIMenuBar: 'children' must be an Array if provided");
                    return false;
                }

                if (childrenHeap)
                {
                    auto* cdata = UIContainer::FromObject(thisObj)->GetData();
                    cdata->Children = JS::Heap<JSObject*>{childrenHeap};
                }

                // mainMenu
                bool mainMenu = false;
                if (!JSHelper2::ReadPropOptionalBool(cx, opts, "mainMenu", mainMenu))
                {
                    JS_ReportErrorUTF8(cx, "UIMenuBar: 'mainMenu' must be a boolean if provided");
                    return false;
                }

                FromObject(thisObj)->GetData()->MainMenu = mainMenu;
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIMenuBar::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenuBar this object");
            return false;
        }

        const bool mainMenu = FromObject(thisObj)->GetData()->MainMenu;

        const bool ok = mainMenu ? ImGui::BeginMainMenuBar() : ImGui::BeginMenuBar();
        if (!ok)
        {
            // Keep End* paired even on failure (matches previous behavior).
            if (mainMenu)
                ImGui::EndMainMenuBar();
            else
                ImGui::EndMenuBar();

            args.rval().setUndefined();
            return true;
        }

        JS::RootedValueArray<0> superArgs(cx);
        JS::RootedValue rval(cx);

        if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", superArgs, &rval))
        {
            if (mainMenu)
                ImGui::EndMainMenuBar();
            else
                ImGui::EndMenuBar();

            args.rval().setUndefined();
            return false;
        }

        if (mainMenu)
            ImGui::EndMainMenuBar();
        else
            ImGui::EndMenuBar();

        args.rval().setUndefined();
        return true;
    }

    bool UIMenuBar::JSGetMainMenu(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenuBar this object");
            return false;
        }

        args.rval().setBoolean(FromObject(thisObj)->GetData()->MainMenu);
        return true;
    }

    bool UIMenuBar::JSSetMainMenu(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenuBar this object");
            return false;
        }

        bool v = false;
        if (!JSHelper2::ReadArgBool(cx, args, 0, v))
        {
            JS_ReportErrorUTF8(cx, "mainMenu must be a boolean");
            return false;
        }

        FromObject(thisObj)->GetData()->MainMenu = v;

        args.rval().setUndefined();
        return true;
    }

    void UIMenuBar::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}

