#include "UIScrollableContainer.h"
#include "../../../ThirdParty/ImGui.h"
#include <js/Array.h>
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"
#include "../Math/Vec2.h"

namespace HS::Script::Api::UI
{
    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, float& outWidth, float& outHeight, JS::Heap<JSObject*>& outPaddingObj, string& outError)
    {
        outWidth = 0.0f;
        outHeight = 0.0f;
        outPaddingObj = JS::Heap<JSObject*>{nullptr};
        outError.clear();

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return false;
        }

        JS::RootedObject opts(cx, &arg.toObject());
        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "width", outWidth))
        {
            outError = "width must be a number";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalFloat(cx, opts, "height", outHeight))
        {
            outError = "height must be a number";
            return false;
        }

        // Try to read padding as a JS Vec2 wrapper; if absent, leave outPaddingObj null so caller can create default
        if (!JSHelper2::ReadPropOptionalVec2(cx, opts, "padding", outPaddingObj))
        {
            outError = "padding must be a Vec2";
            return false;
        }

        if (outWidth < 0.0f)
        {
            outWidth = 0.0f;
        }

        if (outHeight < 0.0f)
        {
            outHeight = 0.0f;
        }

        return true;
    }

    void UIScrollableContainer::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();

        UIContainer::Finalize(gcx, obj);
    }

    void UIScrollableContainer::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->Padding)
        {
            JS::TraceEdge(trc, &data->Padding, "UIScrollableContainer::Padding");
        }
        UIContainer::Trace(trc, obj);
    }

    UIScrollableContainer* UIScrollableContainer::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIScrollableContainer* UIScrollableContainer::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIScrollableContainer::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        // ensure Padding is null-initialized (Heap ctor above handles it)
        FromObject(obj)->SetData(data);
        return UIContainer::InitPrivateData(cx, obj);
    }

    bool UIScrollableContainer::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(
            cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIScrollableContainer::Clasp, args))));

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            float parsedWidth = 0.0f;
            float parsedHeight = 0.0f;
            JS::Heap<JSObject*> parsedPaddingObj{nullptr};

            if (!ParseOptions(cx, v, parsedWidth, parsedHeight, parsedPaddingObj, parseError))
            {
                JS_ReportErrorUTF8(cx, "UIScrollableContainer: %s", parseError.c_str());
                return false;
            }

            auto* inst = FromObject(thisObj);
            auto* data = inst->GetData();

            if (parsedWidth > 0.0f)
            {
                data->Width = parsedWidth;
            }

            if (parsedHeight > 0.0f)
            {
                data->Height = parsedHeight;
            }

            // set padding if provided / parsed; otherwise create default Vec2 wrapper (8,8)
            auto* inst2 = FromObject(thisObj);
            auto* data2 = inst2->GetData();
            if (parsedPaddingObj)
            {
                data2->Padding = parsedPaddingObj;
            }
            else
            {
                // create a default Vec2 and root it
                auto* defaultWrap = Api::Vec2::Create(cx, vec2(0.0f, 0.0f));
                if (!defaultWrap)
                {
                    JS_ReportErrorUTF8(cx, "UIScrollableContainer: failed to create default padding Vec2");
                    return false;
                }
                data2->Padding = Api::Vec2::AsObject(defaultWrap);
            }

            // Also accept optional `children` array in options
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIScrollableContainer: 'children' must be an Array if provided");
                    return false;
                }

                if (childrenHeap)
                {
                    auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                    cdata->Children = JS::Heap<JSObject*>{childrenHeap};
                }
            }
        }
        else
        {
            // No args: initialize default padding
            auto* data = FromObject(thisObj)->GetData();
            auto* defaultWrap = Api::Vec2::Create(cx, vec2(0.0f, 0.0f));
            if (!defaultWrap)
            {
                JS_ReportErrorUTF8(cx, "UIScrollableContainer: failed to create default padding Vec2");
                return false;
            }
            data->Padding = Api::Vec2::AsObject(defaultWrap);
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIScrollableContainer::JSGetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(static_cast<double>(data->Width));
        return true;
    }

    bool UIScrollableContainer::JSSetWidth(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Width))
        {
            JS_ReportErrorUTF8(cx, "width must be a float");
            return false;
        }

        if (data->Width < 0.0f) data->Width = 0.0f;
        args.rval().setUndefined();
        return true;
    }

    bool UIScrollableContainer::JSGetHeight(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setDouble(static_cast<double>(data->Height));
        return true;
    }

    bool UIScrollableContainer::JSSetHeight(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgFloat(cx, args, 0, data->Height))
        {
            JS_ReportErrorUTF8(cx, "height must be a float");
            return false;
        }

        if (data->Height < 0.0f) data->Height = 0.0f;
        args.rval().setUndefined();
        return true;
    }

    // padding accessors
    bool UIScrollableContainer::JSGetPadding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        if (data->Padding)
        {
            JS::RootedObject robj(cx, data->Padding);
            args.rval().setObject(*robj);
            return true;
        }

        // create and store default if missing
        auto* wrap = Api::Vec2::Create(cx, vec2(0.0f, 0.0f));
        if (!wrap)
        {
            JS_ReportErrorUTF8(cx, "Failed to create Vec2 object");
            return false;
        }
        data->Padding = Api::Vec2::AsObject(wrap);
        JS::RootedObject robj(cx, Api::Vec2::AsObject(wrap));
        args.rval().setObject(*robj);
        return true;
    }

    bool UIScrollableContainer::JSSetPadding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        // Accept a Vec2 object (root it) or a plain value convertible to Vec2
        JS::Heap<JSObject*> newPadObj{nullptr};
        if (!JSHelper2::ReadArgVec2(cx, args, 0, newPadObj))
        {
            // try reading as native vec2 and wrap it
            vec2 v;
            if (!JSHelper2::ReadArgVec2(cx, args, 0, v))
            {
                JS_ReportErrorUTF8(cx, "padding must be a Vec2 or [x,y]");
                return false;
            }
            auto* wrap = Api::Vec2::Create(cx, v);
            if (!wrap)
            {
                JS_ReportErrorUTF8(cx, "Failed to create Vec2 object");
                return false;
            }
            newPadObj = Api::Vec2::AsObject(wrap);
        }

        data->Padding = newPadObj;
        args.rval().setUndefined();
        return true;
    }

    bool UIScrollableContainer::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIScrollableContainer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // determine padding vec2 from stored JS object (or default)
        vec2 pad{0.0f, 0.0f};
        if (data->Padding)
        {
            JS::RootedObject pobj(cx, data->Padding);
            vec2 tmp;
            if (JSHelper2::ReadVec2(cx, pobj, tmp))
            {
                pad = tmp;
            }
        }

        ImGui::PushID("uiscroller");
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(pad.x, pad.y));
        if (!ImGui::BeginChild("##uiscroller", ImVec2(data->Width, data->Height), ImGuiChildFlags_Border))
        {
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopID();

            args.rval().setUndefined();
            return true;
        }

        JS::RootedValueArray<0> superArgs(cx);
        JS::RootedValue rval(cx);

        if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", superArgs, &rval))
        {
            ImGui::EndChild();
            ImGui::PopStyleVar();
            ImGui::PopID();

            args.rval().setUndefined();
            return false;
        }

        if (data->ScrollToBottom)
        {
            ImGui::SetScrollHereY(1.0f);
            data->ScrollToBottom = false;
        }

        ImGui::EndChild();
        ImGui::PopStyleVar();
        ImGui::PopID();

        args.rval().setUndefined();
        return true;
    }

    bool UIScrollableContainer::JSFuncScrollToBottom(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIScrollableContainer this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->ScrollToBottom = true;

        args.rval().setUndefined();
        return true;
    }

    void UIScrollableContainer::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }
}
