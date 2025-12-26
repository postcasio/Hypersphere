#include "UIID.h"
#include <js/Conversions.h>
#include "../../JSHelper2.h"
#include "../../../Log.h"

namespace HS::Script::Api::UI
{
    ImGuiID UIID::Data::GetID()
    {
        return ImGui::GetID(Value.c_str());
    }

    string UIID::Data::GetLabelWithID(const string_view& label)
    {
        return string(label) + "###" + Value;
    }

    string UIID::Data::GetLabelWithIDAndPostfix(const string_view& label, const string_view& postfix)
    {
        return string(label) + "###" + Value + string(postfix);
    }

    void UIID::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIID::Trace(JSTracer* /*trc*/, JSObject* /*obj*/)
    {
        // No JS::Heap fields to trace
    }

    bool UIID::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    UIID* UIID::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        InitPrivateData(cx, obj);
        return inst;
    }

    UIID* UIID::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        return Create(cx, obj);
    }

    UIID* UIID::Create(JSContext* cx, const std::string& id)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        auto* wrapper = Create(cx, obj);
        wrapper->GetData()->Value = id;
        return wrapper;
    }

    bool UIID::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIID::Clasp, args))));
        if (!thisObj) return false;

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Value))
        {
            JS_ReportErrorUTF8(cx, "value is required and must be a string");
            return false;
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIID::JSGetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Value));
        return true;
    }

    bool UIID::JSSetValue(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Value))
        {
            JS_ReportErrorUTF8(cx, "value must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    void UIID::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };
    }

    void UIID::Dispose()
    {
        // nothing to free besides Data which is freed by Finalize
    }
}
