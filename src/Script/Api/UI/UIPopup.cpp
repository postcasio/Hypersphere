#include "UIPopup.h"
#include "UIID.h"
#include "UIContainer.h"
#include "../../JSHelper2.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include <imgui.h>

namespace HS::Script::Api::UI
{
    void UIPopup::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIPopup::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        JS::TraceEdge(trc, &data->Id, "UIPopup::Id");
        UIContainer::Trace(trc, obj);
    }

    UIPopup* UIPopup::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UIPopup* UIPopup::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }
        return inst;
    }

    bool UIPopup::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UIPopup::ParseOptions(JSContext* cx, JS::HandleValue arg, JS::MutableHandleObject outId, std::string& outError)
    {
        outError.clear();
        if (!arg.isObject())
        {
            outError = "options must be an object";
            return true;
        }

        JS::RootedObject opts(cx, &arg.toObject());
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "id", UIID::Proto, outId))
        {
            outError = "id must be a UIID instance";
            return false;
        }

        return true;
    }

    bool UIPopup::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIPopup::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIPopup this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            std::string parseError;
            JS::RootedObject idObj(cx);
            if (!ParseOptions(cx, v, &idObj, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIPopup: %s", parseError.c_str());
                return false;
            }

            if (idObj)
            {
                data->Id = idObj;
            }

            // Optional: modal
            {
                JS::RootedObject opts(cx, &v.toObject());
                if (!JSHelper2::ReadPropOptionalBool(cx, opts, "modal", data->Modal))
                {
                    JS_ReportErrorUTF8(cx, "UIPopup: modal must be a boolean");
                    return false;
                }
            }

            // Optional: title
            {
                JS::RootedObject opts(cx, &v.toObject());
                if (!JSHelper2::ReadPropOptionalString(cx, opts, "title", data->Title))
                {
                    JS_ReportErrorUTF8(cx, "UIPopup: title must be a string");
                    return false;
                }
            }

            // Optional: children array
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIPopup: 'children' must be an Array if provided");
                    return false;
                }

                if (childrenHeap)
                {
                    auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                    cdata->Children = JS::Heap<JSObject*>{childrenHeap};
                }
            }
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIPopup::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        if (data->Id)
        {
            args.rval().setObject(*data->Id);
            return true;
        }
        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "id must be a UIID instance");
            return false;
        }

        data->Id = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSGetOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->IsOpen);
        return true;
    }

    bool UIPopup::JSSetOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->IsOpen))
        {
            JS_ReportErrorUTF8(cx, "open must be a boolean");
            return false;
        }

        // Defer the actual ImGui::OpenPopup() call until the next render().
        // This matches ImGui's expected "open then begin" flow within the same frame.
        if (data->IsOpen)
        {
            data->OpenNextRender = true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSGetModal(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->Modal);
        return true;
    }

    bool UIPopup::JSSetModal(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->Modal))
        {
            JS_ReportErrorUTF8(cx, "modal must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        JS::RootedString s(cx, JSHelper2::CreateString(cx, data->Title));
        if (!s)
        {
            return false;
        }
        args.rval().setString(s);
        return true;
    }

    bool UIPopup::JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Title))
        {
            JS_ReportErrorUTF8(cx, "title must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIPopup this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!data->Id)
        {
            JS_ReportErrorUTF8(cx, "UIPopup: missing id");
            return false;
        }

        std::string idLabel = UIID::FromObject(data->Id)->GetData()->GetLabelWithID(data->Title);

        // If we were asked to open, do it now (right before BeginPopup/BeginPopupModal).
        if (data->OpenNextRender)
        {
            data->OpenNextRender = false;
            ImGui::OpenPopup(idLabel.c_str());
        }

        bool began = false;
        if (data->Modal)
        {
            began = ImGui::BeginPopupModal(idLabel.c_str());
        }
        else
        {
            began = ImGui::BeginPopup(idLabel.c_str(), ImGuiWindowFlags_AlwaysAutoResize);
        }

        if (!began)
        {
            args.rval().setUndefined();
            return true;
        }

        ImGui::PushID(idLabel.c_str());

        // Render children via super.render()
        JS::RootedValueArray<0> argv(cx);
        JS::RootedValue rval(cx);
        if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", argv, &rval))
        {
            ImGui::PopID();
            ImGui::EndPopup();
            return false;
        }
        ImGui::PopID();
        ImGui::EndPopup();

        args.rval().setUndefined();
        return true;
    }

    bool UIPopup::JSFuncOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIPopup this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (!data->Id)
        {
            JS_ReportErrorUTF8(cx, "UIPopup: missing id");
            return false;
        }

        std::string idLabel = UIID::FromObject(data->Id)->GetData()->GetLabelWithID(data->Title);
        ImGui::OpenPopup(idLabel.c_str());

        args.rval().setUndefined();
        return true;
    }

    void UIPopup::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
