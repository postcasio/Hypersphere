#include "UIMenu.h"
#include "UIID.h"
#include <imgui.h>
#include <js/Array.h>
#include <js/RootingAPI.h>
#include <js/Conversions.h>
#include "../../JSHelper2.h"

namespace HS::Script::Api::UI
{
    void UIMenu::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        delete data;
        UIContainer::Finalize(gcx, obj);
    }

    void UIMenu::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Id)
        {
            JS::TraceEdge(trc, &data->Id, "UIMenu::Id");
        }
        UIContainer::Trace(trc, obj);
    }

    UIMenu* UIMenu::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIMenu* UIMenu::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIMenu::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        // ensure Id is initialized to null
        data->Id = JS::Heap<JSObject*>{nullptr};
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, std::string& outLabel, JS::Heap<JSObject*>& outChildren, JS::Heap<JSObject*>& outId, std::string& outError)
    {
        outLabel.clear();
        outChildren = JS::Heap<JSObject*>{nullptr};
        outId = JS::Heap<JSObject*>{nullptr};

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());

        if (!JSHelper2::ReadPropOptionalString(cx, opts, "label", outLabel) && JS_IsExceptionPending(cx))
        {
            outError = "label must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", outChildren))
        {
            outError = "'children' must be an Array if provided";
            return false;
        }

        // optional id (must be a UIID instance if provided)
        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadPropWrapperObject(cx, opts, "id", UIID::Proto, &idObj))
        {
            outError = "id must be a UIID instance";
            return false;
        }

        if (idObj)
        {
            outId = JS::Heap<JSObject*>{idObj};
        }

        return true;
    }

    bool UIMenu::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIMenu::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenu this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            JS::Heap<JSObject*> childrenHeap{nullptr};
            JS::Heap<JSObject*> idHeap{nullptr};
            std::string parseError;
            std::string label;

            if (!ParseOptions(cx, v, label, childrenHeap, idHeap, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIMenu: %s", parseError.c_str());
                return false;
            }

            if (!label.empty())
            {
                data->Label = label;
            }

            if (idHeap)
            {
                data->Id = JS::Heap<JSObject*>{idHeap};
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

    // Getter for 'label'
    bool UIMenu::JSGetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Label));
        return true;
    }

    // Setter for 'label'
    bool UIMenu::JSSetLabel(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Label))
        {
            JS_ReportErrorUTF8(cx, "label must be a string");
            return false;
        }

        return true;
    }

    // Getter for 'id'
    bool UIMenu::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Id)
        {
            args.rval().setObject(*data->Id);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    // Setter for 'id'
    bool UIMenu::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject idObj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &idObj))
        {
            JS_ReportErrorUTF8(cx, "id must be a UIID instance");
            return false;
        }

        if (idObj)
        {
            data->Id = JS::Heap<JSObject*>{idObj};
        }
        else
        {
            data->Id = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIMenu::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIMenu this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // Render children helper (shared by menu and label-less mode)
        auto renderChildren = [&]() -> bool {
            auto* cdata = UIContainer::FromObject(thisObj)->GetData();
            JS::RootedObject childrenObj(cx, cdata->Children);

            uint32_t len = 0;
            if (childrenObj && JS::GetArrayLength(cx, childrenObj, &len))
            {
                for (uint32_t i = 0; i < len; ++i)
                {
                    JS::RootedValue elem(cx);
                    if (!JS_GetElement(cx, childrenObj, i, &elem))
                    {
                        return false;
                    }
                    if (!elem.isObject())
                    {
                        continue;
                    }
                    JS::RootedObject childObj(cx, &elem.toObject());

                    JS::RootedValue rval(cx);
                    JS::RootedValueArray<0> argv(cx);
                    if (!JSHelper2::CallMethod(cx, childObj, "render", argv, &rval))
                    {
                        return false; // propagate error
                    }
                }
            }

            return true;
        };

        // If label is empty/undefined, don't create an ImGui menu.
        // Just render children directly.
        if (data->Label.empty())
        {
            if (!renderChildren())
            {
                return false;
            }

            args.rval().setUndefined();
            return true;
        }

        // Label present -> use UIID to make it unique and wrap children in a menu.
        if (!data->Id)
        {
            JS_ReportErrorUTF8(cx, "UIMenu: id is required when label is provided");
            return false;
        }

        auto* udata = UIID::FromObject(data->Id)->GetData();
        string label = udata->GetLabelWithID(data->Label);

        if (ImGui::BeginMenu(label.c_str()))
        {
            if (!renderChildren())
            {
                ImGui::EndMenu();
                return false;
            }

            ImGui::EndMenu();
        }

        args.rval().setUndefined();
        return true;
    }

    void UIMenu::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                 StaticProperties, StaticMethods)};
    }
}
