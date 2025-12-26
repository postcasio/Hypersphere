#include "UIDockSpace.h"
#include "UIWindowClass.h"
#include "UIID.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"
#include <js/Array.h>
#include <objc/objc.h>

namespace HS::Script::Api::UI
{
    void UIDockSpace::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIDockSpace::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        JS::TraceEdge(trc, &data->WindowClass, "UIDockSpace::WindowClass");
        JS::TraceEdge(trc, &data->Id, "UIDockSpace::Id");

        UIWidget::Trace(trc, obj);
    }

    UIDockSpace* UIDockSpace::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIDockSpace* UIDockSpace::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIDockSpace::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});

        return UIWidget::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg, JS::MutableHandleObject outWindowClass,
                             string& outError, JS::MutableHandleObject outId, ImGuiDockNodeFlags& outFlags)
    {
        outError.clear();
        outFlags = ImGuiDockNodeFlags_None;

        JS::RootedObject opts(cx);
        if (!JSHelper2::ReadObject(cx, arg, &opts))
        {
            outError = "options must be an object";
            return false;
        }

        if (!JSHelper2::ReadPropWrapperObject(cx, opts, "windowClass", UIWindowClass::Proto, outWindowClass))
        {
            outError = "windowClass must be a UIWindowClass";
            return false;
        }

        if (!JSHelper2::ReadPropWrapperObject(cx, opts, "id", UIID::Proto, outId))
        {
            outError = "id must be a UIID instance";
            return false;
        }

        // Read optional flags numeric value
        JS::RootedValue val(cx);
        if (JS_GetProperty(cx, opts, "flags", &val) && !val.isUndefined())
        {
            u32 tmp;
            if (!JSHelper2::ReadUint32(cx, val, tmp))
            {
                outError = "flags must be a number";
                return false;
            }
            outFlags = static_cast<ImGuiDockNodeFlags>(tmp);
        }

        return true;
    }


    bool UIDockSpace::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIDockSpace::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;
            JS::RootedObject wclassObj(cx);
            JS::RootedObject idObj(cx);
            ImGuiDockNodeFlags flags = ImGuiDockNodeFlags_None;
            if (!ParseOptions(cx, v, &wclassObj, parseError, &idObj, flags))
            {
                JS_ReportErrorUTF8(cx, "UIDockSpace: %s", parseError.c_str());
                return false;
            }

            if (wclassObj)
            {
                data->WindowClass = wclassObj;
            }

            if (idObj)
            {
                data->Id = idObj;
            }

            data->Flags = flags;
        }
        else
        {
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    void UIDockSpace::SetupDockSpace(ImGuiID dockSpaceId)
    {
    }

    bool UIDockSpace::JSGetWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (data->WindowClass)
        {
            args.rval().setObject(*data->WindowClass);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIDockSpace::JSSetWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIWindowClass::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "windowClass must be a UIWindowClass");
            return false;
        }

        data->WindowClass = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIDockSpace::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (data->Id)
        {
            args.rval().setObject(*data->Id);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIDockSpace::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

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

    bool UIDockSpace::JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setInt32(static_cast<i32>(data->Flags));
        return true;
    }

    bool UIDockSpace::JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "flags must be a number");
            return false;
        }
        data->Flags = static_cast<ImGuiDockNodeFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIDockSpace::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIDockSpace this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        auto* idData = UIID::FromObject(data->Id)->GetData();
        auto* classData = UIWindowClass::FromObject(data->WindowClass)->GetData();

        ImGuiWindowClass windowClass(classData->GetWindowClass());

        //open ? ImGuiDockNodeFlags_None : ImGuiDockNodeFlags_KeepAliveOnly
        ImGuiID dockSpaceId = idData->GetID();

        const auto available = ImGui::GetContentRegionAvail();

        ImGui::DockSpace(dockSpaceId, ImVec2(0, 0), data->Flags, &windowClass);
        //
        // if (data->FirstRender)
        // {
        //     ImGui::DockBuilderRemoveNode(dockSpaceId);
        //     ImGui::DockBuilderAddNode(dockSpaceId, data->Flags | ImGuiDockNodeFlags_DockSpace);
        //     ImGui::DockBuilderSetNodeSize(dockSpaceId, available);
        //
        //     SetupDockSpace(dockSpaceId);
        //
        //     data->DockSpaceId = dockSpaceId;
        //
        //     ImGui::DockBuilderFinish(dockSpaceId);
        //
        //     data->FirstRender = false;
        // }

        args.rval().setUndefined();
        return true;
    }

    void UIDockSpace::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Initialize class with UIWidget's prototype as parent so UIDockSpace inherits Container behavior
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIWidget::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };

        // Expose ImGuiDockNodeFlags into the global JS object for convenience
        JS::RootedObject dockNodeFlags(cx, JS_NewPlainObject(cx));

        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "None", static_cast<u32>(ImGuiDockNodeFlags_None));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "KeepAliveOnly",
                                     static_cast<u32>(ImGuiDockNodeFlags_KeepAliveOnly));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "NoDockingOverCentralNode",
                                     static_cast<u32>(ImGuiDockNodeFlags_NoDockingOverCentralNode));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "PassthruCentralNode",
                                     static_cast<u32>(ImGuiDockNodeFlags_PassthruCentralNode));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "NoDockingSplit",
                                     static_cast<u32>(ImGuiDockNodeFlags_NoDockingSplit));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "NoResize", static_cast<u32>(ImGuiDockNodeFlags_NoResize));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "AutoHideTabBar",
                                     static_cast<u32>(ImGuiDockNodeFlags_AutoHideTabBar));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "NoUndocking",
                                     static_cast<u32>(ImGuiDockNodeFlags_NoUndocking));
        JSHelper2::SetPropertyUint32(cx, dockNodeFlags, "NoDockingOverCentralNode",
                                     static_cast<u32>(ImGuiDockNodeFlags_NoDockingOverCentralNode));


        JS::RootedValue dockNodeFlagsVal(cx, JS::ObjectValue(*dockNodeFlags));
        JSHelper2::SetPropertyValue(cx, global, "UIDockNodeFlags", dockNodeFlagsVal);
    }
}
