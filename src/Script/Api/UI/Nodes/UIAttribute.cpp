#include "UIAttribute.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../../JSHelper2.h"
#include "../../Math/Vec4.h"
#include <imnodes.h>
#include <imgui.h>
#include <algorithm>

namespace HS::Script::Api::UI
{
    void UIAttribute::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
        UIContainer::Finalize(gcx, obj);
    }

    void UIAttribute::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->PinColorObj) JS::TraceEdge(trc, &data->PinColorObj, "UIAttribute::PinColorObj");
        UIContainer::Trace(trc, obj);
    }

    bool UIAttribute::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* data = new Data{};
        FromObject(obj)->SetData(data);
        data->PinColorObj = nullptr;
        return UIContainer::InitPrivateData(cx, obj);
    }

    UIAttribute* UIAttribute::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    UIAttribute* UIAttribute::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIAttribute::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIAttribute::Clasp, args))));

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            if (!v.isObject())
            {
                JS_ReportErrorUTF8(cx, "UIAttribute: options must be an object");
                return false;
            }

            JS::RootedObject opts(cx, &v.toObject());

            // required integer id
            i32 id = 0;
            if (!JSHelper2::ReadPropInt32(cx, opts, "id", id))
            {
                JS_ReportErrorUTF8(cx, "UIAttribute: 'id' is required and must be an integer");
                return false;
            }

            // optional title
            std::string title;
            if (!JSHelper2::ReadPropOptionalString(cx, opts, "title", title))
            {
                title.clear();
            }

            // optional ioType (enum)
            u32 ioType = 0;
            if (!JSHelper2::ReadPropOptionalUint32(cx, opts, "ioType", ioType))
            {
                // leave default 0 if property absent; if present but invalid, error
                JS_ReportErrorUTF8(cx, "UIAttribute: 'ioType' must be an unsigned integer if provided");
                return false;
            }

            // optional children
            JS::Heap<JSObject*> childrenHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
            {
                JS_ReportErrorUTF8(cx, "UIAttribute: 'children' must be an Array if provided");
                return false;
            }
            if (childrenHeap)
            {
                auto* cdata = reinterpret_cast<UIContainer::Data*>(UIContainer::FromObject(thisObj)->GetData());
                cdata->Children = JS::Heap<JSObject*>{childrenHeap};
            }

            // optional pinColor (Vec4)
            JS::Heap<JSObject*> pinColorHeap{nullptr};
            if (!JSHelper2::ReadPropOptionalVec4(cx, opts, "pinColor", pinColorHeap))
            {
                if (JS_IsExceptionPending(cx))
                {
                    JS_ReportErrorUTF8(cx, "UIAttribute: 'pinColor' must be a Vec4 instance");
                    return false;
                }
            }
            if (pinColorHeap)
            {
                auto* data = FromObject(thisObj)->GetData();
                data->PinColorObj = JS::Heap<JSObject*>{pinColorHeap};
            }

            // optional pinShape (enum UIPinShape / ImNodesPinShape)
            u32 pinShape = 0; // default Circle
            if (!JSHelper2::ReadPropOptionalUint32(cx, opts, "pinShape", pinShape))
            {
                // if present but invalid, ReadPropOptionalUint32 returns false and sets exception
                if (JS_IsExceptionPending(cx))
                {
                    JS_ReportErrorUTF8(cx, "UIAttribute: 'pinShape' must be an unsigned integer if provided");
                    return false;
                }
                // else property absent, leave default
            }

            auto* data = FromObject(thisObj)->GetData();
            data->Id = id;
            data->Title = std::move(title);
            data->IOType = ioType;
            data->PinShape = pinShape;
        }
        else
        {
            JS_ReportErrorUTF8(cx, "UIAttribute: options object is required");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIAttribute::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIAttribute this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValueArray<0> emptyArgs{cx};
        JS::RootedValue rval(cx);

        // If pin color present, push ImNodes pin color style
        bool pushedPinColor = false;
        if (data->PinColorObj)
        {
            auto* cdata = Vec4::FromObject(data->PinColorObj)->GetData();
            ImNodes::PushColorStyle(ImNodesCol_Pin, ImColor(cdata->Value.x, cdata->Value.y, cdata->Value.z, cdata->Value.w));
            ImNodes::PushColorStyle(ImNodesCol_PinHovered, ImColor(cdata->Value.x, cdata->Value.y, cdata->Value.z, cdata->Value.w));
            pushedPinColor = true;
        }

        // Begin attribute depending on IOType, then immediately end it
        if (data->IOType == 0)
        {
            ImNodes::PushAttributeFlag(ImNodesAttributeFlags_EnableLinkDetachWithDragClick);
            ImNodes::BeginInputAttribute(data->Id, static_cast<ImNodesPinShape>(data->PinShape));

            JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", emptyArgs, &rval);

            ImNodes::EndInputAttribute();
            ImNodes::PopAttributeFlag();
        }
        else if (data->IOType == 1)
        {
            ImNodes::BeginOutputAttribute(data->Id, static_cast<ImNodesPinShape>(data->PinShape));

            JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", emptyArgs, &rval);

            ImNodes::EndOutputAttribute();
        }
        else if (data->IOType == 2)
        {
            ImNodes::BeginStaticAttribute(data->Id);

            JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", emptyArgs, &rval);

            ImNodes::EndStaticAttribute();
        }

        // Pop pin color style if it was pushed
        if (pushedPinColor)
        {
            ImNodes::PopColorStyle();
            ImNodes::PopColorStyle();
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIAttribute::JSGetPinColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->PinColorObj)
        {
            args.rval().setObject(*data->PinColorObj);
        }
        else
        {
            args.rval().setUndefined();
        }
        return true;
    }

    bool UIAttribute::JSSetPinColor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedValue v(cx, args.get(0));
        if (v.isNull() || v.isUndefined())
        {
            data->PinColorObj = nullptr;
            args.rval().setUndefined();
            return true;
        }

        if (!v.isObject())
        {
            JS_ReportErrorUTF8(cx, "pinColor must be a Vec4 instance");
            return false;
        }

        JS::Heap<JSObject*> o{nullptr};
        if (!JSHelper2::ReadArgVec4(cx, args, 0, o))
        {
            JS_ReportErrorUTF8(cx, "pinColor must be a Vec4 instance");
            return false;
        }

        data->PinColorObj = o;

        args.rval().setUndefined();
        return true;
    }

    // Getter for pinShape (numeric enum)
    bool UIAttribute::JSGetPinShape(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();
        args.rval().setNumber(data->PinShape);
        return true;
    }

    // Setter for pinShape (expects an unsigned integer)
    bool UIAttribute::JSSetPinShape(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        u32 shape = 0;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, shape))
        {
            JS_ReportErrorUTF8(cx, "pinShape must be an unsigned integer");
            return false;
        }

        data->PinShape = shape;

        args.rval().setUndefined();
        return true;
    }

    void UIAttribute::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Initialize class
        Proto = {cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                                  StaticProperties, StaticMethods)};

        // Create a simple enum-like object UIAttributeIOType with Input and Output properties
        JS::RootedObject ioObj(cx, JS_NewPlainObject(cx));
        if (ioObj)
        {
            JS::RootedValue vInput(cx, JS::NumberValue(0));
            JS::RootedValue vOutput(cx, JS::NumberValue(1));
            JS::RootedValue vStatic(cx, JS::NumberValue(2));
            JS_DefineProperty(cx, ioObj, "Input", vInput, JSPROP_ENUMERATE | JSPROP_READONLY | JSPROP_PERMANENT);
            JS_DefineProperty(cx, ioObj, "Output", vOutput, JSPROP_ENUMERATE | JSPROP_READONLY | JSPROP_PERMANENT);
            JS_DefineProperty(cx, ioObj, "Static", vStatic, JSPROP_ENUMERATE | JSPROP_READONLY | JSPROP_PERMANENT);

            // Attach to global
            JS_DefineProperty(cx, global, "UIAttributeIOType", ioObj, JSPROP_ENUMERATE | JSPROP_READONLY | JSPROP_PERMANENT);
        }
    }
}
