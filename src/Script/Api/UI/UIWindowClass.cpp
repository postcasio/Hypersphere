#include "UIWindowClass.h"
#include "UIID.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>

namespace HS::Script::Api::UI
{
    using Script::JSHelper2;

    void UIWindowClass::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    void UIWindowClass::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        JS::TraceEdge(trc, &data->ClassId, "UIWindowClass::ClassId");
        JS::TraceEdge(trc, &data->ParentViewportId, "UIWindowClass::ParentViewportId");
        JS::TraceEdge(trc, &data->FocusRouteParentWindowId, "UIWindowClass::FocusRouteParentWindowId");
    }

    UIWindowClass* UIWindowClass::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        return Create(cx, obj);
    }

    UIWindowClass* UIWindowClass::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    bool UIWindowClass::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    bool UIWindowClass::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        JS::RootedObject thisObj(
            cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIWindowClass::Clasp, args))));
        if (!thisObj) return false;

        auto* data = FromObject(thisObj)->GetData();

        ImGuiWindowClass defaults{};
        // copy defaults to our fields
        // ClassId/ParentViewportId/FocusRouteParentWindowId will remain null by default
        data->ViewportFlagsOverrideSet = defaults.ViewportFlagsOverrideSet;
        data->ViewportFlagsOverrideClear = defaults.ViewportFlagsOverrideClear;
        data->TabItemFlagsOverrideSet = defaults.TabItemFlagsOverrideSet;
        data->DockNodeFlagsOverrideSet = defaults.DockNodeFlagsOverrideSet;
        data->DockingAlwaysTabBar = defaults.DockingAlwaysTabBar;
        data->DockingAllowUnclassed = defaults.DockingAllowUnclassed;


        JS::RootedObject o(cx);

        if (!JSHelper2::ReadArgObject(cx, args, 0, &o))
        {
            JS_ReportErrorUTF8(cx, "options is required and must be an object");
            return false;
        }

        JS::RootedValue val(cx);

        {
            JS::RootedObject propObj(cx);
            if (!JSHelper2::ReadPropOptionalWrapperObject(cx, o, "classId", UIID::Proto, &propObj))
            {
                JS_ReportErrorUTF8(cx, "classId must be a UIID instance");
                return false;
            }

            // Store the provided UIID wrapper object so we retain a JS reference
            data->ClassId = propObj;
        }

        {
            JS::RootedObject propObj(cx);
            if (!JSHelper2::ReadPropOptionalWrapperObject(cx, o, "parentViewportId", UIID::Proto, &propObj))
            {
                JS_ReportErrorUTF8(cx, "parentViewportId must be a UIID instance");
                return false;
            }

            data->ParentViewportId = propObj;
        }

        {
            JS::RootedObject propObj(cx);
            if (!JSHelper2::ReadPropOptionalWrapperObject(cx, o, "focusRouteParentWindowId", UIID::Proto, &propObj))
            {
                JS_ReportErrorUTF8(cx, "focusRouteParentWindowId must be a UIID instance");
                return false;
            }

            data->FocusRouteParentWindowId = propObj;
        }

        if (JS_GetProperty(cx, o, "viewportFlagsOverrideSet", &val) && !val.isUndefined())
        {
            u32 tmp;
            if (!JSHelper2::ReadUint32(cx, val, tmp))
            {
                JS_ReportErrorUTF8(cx, "viewportFlagsOverrideSet must be a number");
                return false;
            }
            data->ViewportFlagsOverrideSet = static_cast<ImGuiViewportFlags>(tmp);
        }

        if (JS_GetProperty(cx, o, "viewportFlagsOverrideClear", &val) && !val.isUndefined())
        {
            u32 tmp;
            if (!JSHelper2::ReadUint32(cx, val, tmp))
            {
                JS_ReportErrorUTF8(cx, "viewportFlagsOverrideClear must be a number");
                return false;
            }
            data->ViewportFlagsOverrideClear = static_cast<ImGuiViewportFlags>(tmp);
        }

        if (JS_GetProperty(cx, o, "tabItemFlagsOverrideSet", &val) && !val.isUndefined())
        {
            u32 tmp;
            if (!JSHelper2::ReadUint32(cx, val, tmp))
            {
                JS_ReportErrorUTF8(cx, "tabItemFlagsOverrideSet must be a number");
                return false;
            }
            data->TabItemFlagsOverrideSet = static_cast<ImGuiTabItemFlags>(tmp);
        }

        if (JS_GetProperty(cx, o, "dockNodeFlagsOverrideSet", &val) && !val.isUndefined())
        {
            u32 tmp;
            if (!JSHelper2::ReadUint32(cx, val, tmp))
            {
                JS_ReportErrorUTF8(cx, "dockNodeFlagsOverrideSet must be a number");
                return false;
            }
            data->DockNodeFlagsOverrideSet = static_cast<ImGuiDockNodeFlags>(tmp);
        }


        if (!JSHelper2::ReadPropOptionalBool(cx, o, "dockingAlwaysTabBar", data->DockingAlwaysTabBar))
        {
            JS_ReportErrorUTF8(cx, "dockingAlwaysTabBar must be a boolean");
            return false;
        }


        if (!JSHelper2::ReadPropOptionalBool(cx, o, "dockingAllowUnclassed", data->DockingAllowUnclassed))
        {
            JS_ReportErrorUTF8(cx, "dockingAllowUnclassed must be a boolean");
            return false;
        }


        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIWindowClass::JSSetClassId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "classId must be a UIID");
            return false;
        }
        // store provided wrapper
        data->ClassId = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetClassId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        // If we have a stored wrapper, return it; otherwise create from empty
        if (data->ClassId)
        {
            args.rval().setObject(*data->ClassId);
            return true;
        }

        JS::RootedObject out(cx, UIID::AsObject(UIID::Create(cx, std::string("0"))));
        if (!out) return false;
        args.rval().setObject(*out);
        return true;
    }

    // ParentViewportId uses UIID wrapper
    bool UIWindowClass::JSSetParentViewportId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "parentViewportId must be a UIID");
            return false;
        }
        // store provided wrapper
        data->ParentViewportId = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetParentViewportId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->ParentViewportId)
        {
            args.rval().setObject(*data->ParentViewportId);
            return true;
        }

        JS::RootedObject out(cx, UIID::AsObject(UIID::Create(cx, std::string("-1"))));
        if (!out) return false;
        args.rval().setObject(*out);
        return true;
    }

    // FocusRouteParentWindowId uses UIID wrapper
    bool UIWindowClass::JSSetFocusRouteParentWindowId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "focusRouteParentWindowId must be a UIID");
            return false;
        }
        // store provided wrapper
        data->FocusRouteParentWindowId = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetFocusRouteParentWindowId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->FocusRouteParentWindowId)
        {
            args.rval().setObject(*data->FocusRouteParentWindowId);
            return true;
        }

        JS::RootedObject out(cx, UIID::AsObject(UIID::Create(cx, std::string("0"))));
        if (!out) return false;
        args.rval().setObject(*out);
        return true;
    }

    bool UIWindowClass::JSSetViewportFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "viewportFlagsOverrideSet must be a number");
            return false;
        }
        data->ViewportFlagsOverrideSet = static_cast<ImGuiViewportFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetViewportFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<i32>(data->ViewportFlagsOverrideSet));
        return true;
    }

    bool UIWindowClass::JSSetViewportFlagsOverrideClear(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "viewportFlagsOverrideClear must be a number");
            return false;
        }
        data->ViewportFlagsOverrideClear = static_cast<ImGuiViewportFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetViewportFlagsOverrideClear(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<i32>(data->ViewportFlagsOverrideClear));
        return true;
    }

    bool UIWindowClass::JSSetTabItemFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "tabItemFlagsOverrideSet must be a number");
            return false;
        }
        data->TabItemFlagsOverrideSet = static_cast<ImGuiTabItemFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetTabItemFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<i32>(data->TabItemFlagsOverrideSet));
        return true;
    }

    bool UIWindowClass::JSSetDockNodeFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "dockNodeFlagsOverrideSet must be a number");
            return false;
        }
        data->DockNodeFlagsOverrideSet = static_cast<ImGuiDockNodeFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetDockNodeFlagsOverrideSet(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setInt32(static_cast<i32>(data->DockNodeFlagsOverrideSet));
        return true;
    }

    // Bool getters/setters
    bool UIWindowClass::JSSetDockingAlwaysTabBar(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        bool tmp;
        if (!JSHelper2::ReadArgBool(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "dockingAlwaysTabBar must be a boolean");
            return false;
        }
        data->DockingAlwaysTabBar = tmp;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetDockingAlwaysTabBar(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->DockingAlwaysTabBar);
        return true;
    }

    bool UIWindowClass::JSSetDockingAllowUnclassed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid ImGuiWindowClass this object");
            return false;
        }
        auto* data = FromObject(thisObj)->GetData();
        bool tmp;
        if (!JSHelper2::ReadArgBool(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "dockingAllowUnclassed must be a boolean");
            return false;
        }
        data->DockingAllowUnclassed = tmp;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindowClass::JSGetDockingAllowUnclassed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();
        args.rval().setBoolean(data->DockingAllowUnclassed);
        return true;
    }

    void UIWindowClass::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Expose ImGui viewport/tab/dock flags to JS as plain objects so scripts can build flag bitmasks
        JS::RootedObject viewportFlags(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "None", static_cast<u32>(0));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoDecoration",
                                     static_cast<u32>(ImGuiViewportFlags_NoDecoration));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "TopMost", static_cast<u32>(ImGuiViewportFlags_TopMost));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoTaskBarIcon",
                                     static_cast<u32>(ImGuiViewportFlags_NoTaskBarIcon));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoFocusOnAppearing",
                                     static_cast<u32>(ImGuiViewportFlags_NoFocusOnAppearing));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoInputs", static_cast<u32>(ImGuiViewportFlags_NoInputs));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoRendererClear",
                                     static_cast<u32>(ImGuiViewportFlags_NoRendererClear));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "NoAutoMerge",
                                     static_cast<u32>(ImGuiViewportFlags_NoAutoMerge));
        JSHelper2::SetPropertyUint32(cx, viewportFlags, "CanHostOtherWindows",
                                     static_cast<u32>(ImGuiViewportFlags_CanHostOtherWindows));
        JS::RootedValue viewportFlagsVal(cx, JS::ObjectValue(*viewportFlags));
        JS_SetProperty(cx, global, "UIViewportFlags", viewportFlagsVal);

        JS::RootedObject tabItemFlags(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "None", static_cast<u32>(ImGuiTabItemFlags_None));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "UnsavedDocument",
                                     static_cast<u32>(ImGuiTabItemFlags_UnsavedDocument));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "SetSelected", static_cast<u32>(ImGuiTabItemFlags_SetSelected));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "NoCloseWithMiddleMouseButton",
                                     static_cast<u32>(ImGuiTabItemFlags_NoCloseWithMiddleMouseButton));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "NoPushId", static_cast<u32>(ImGuiTabItemFlags_NoPushId));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "NoTooltip", static_cast<u32>(ImGuiTabItemFlags_NoTooltip));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "NoReorder", static_cast<u32>(ImGuiTabItemFlags_NoReorder));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "Leading", static_cast<u32>(ImGuiTabItemFlags_Leading));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "Trailing", static_cast<u32>(ImGuiTabItemFlags_Trailing));
        JSHelper2::SetPropertyUint32(cx, tabItemFlags, "NoAssumedClosure",
                                     static_cast<u32>(ImGuiTabItemFlags_NoAssumedClosure));
        JS::RootedValue tabItemFlagsVal(cx, JS::ObjectValue(*tabItemFlags));
        JS_SetProperty(cx, global, "UITabItemFlags", tabItemFlagsVal);
    }

    ImGuiWindowClass UIWindowClass::Data::GetWindowClass() const
    {
        ImGuiWindowClass out{};
        out = ImGuiWindowClass();

        if (ClassId)
        {
            auto* data = UIID::FromObject(ClassId)->GetData();
            out.ClassId = data->GetID();
        }

        if (ParentViewportId)
        {
            auto* data = UIID::FromObject(ParentViewportId)->GetData();
            out.ParentViewportId = data->GetID();
        }

        if (FocusRouteParentWindowId)
        {
            auto* data = UIID::FromObject(FocusRouteParentWindowId)->GetData();
            out.FocusRouteParentWindowId = data->GetID();
        }

        out.ViewportFlagsOverrideSet = ViewportFlagsOverrideSet;
        out.ViewportFlagsOverrideClear = ViewportFlagsOverrideClear;
        out.TabItemFlagsOverrideSet = TabItemFlagsOverrideSet;
        out.DockNodeFlagsOverrideSet = DockNodeFlagsOverrideSet;
        out.DockingAlwaysTabBar = DockingAlwaysTabBar;
        out.DockingAllowUnclassed = DockingAllowUnclassed;

        return out;
    }
}
