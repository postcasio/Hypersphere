#include "UIWindow.h"
#include "UIWindowClass.h"
#include "UIID.h"
#include "UIMenuBar.h"
#include <js/Conversions.h>
#include <js/RootingAPI.h>
#include "../../JSHelper2.h"
#include <js/Array.h>
#include <objc/objc.h>
#include "../Math/UVec2.h"

namespace HS::Script::Api::UI
{
    void UIWindow::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        delete FromObject(obj)->GetData();

        UIContainer::Finalize(gcx, obj);
    }

    void UIWindow::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();

        // Trace the stored UIWindowClass wrapper if present so GC knows the reference
        JS::TraceEdge(trc, &data->WindowClass, "UIWindow::WindowClass");
        JS::TraceEdge(trc, &data->Id, "UIWindow::Id");
        // Trace dockspace related wrappers
        JS::TraceEdge(trc, &data->DockSpaceWindowClass, "UIWindow::DockSpaceWindowClass");
        JS::TraceEdge(trc, &data->DockSpaceId, "UIWindow::DockSpaceId");
        // Trace menu bar wrapper
        JS::TraceEdge(trc, &data->MenuBar, "UIWindow::MenuBar");

        UIContainer::Trace(trc, obj);
    }

    UIWindow* UIWindow::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;

        return Create(cx, obj);
    }

    UIWindow* UIWindow::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);

        if (!InitPrivateData(cx, obj))
        {
            return nullptr;
        }

        return inst;
    }

    bool UIWindow::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});

        return UIContainer::InitPrivateData(cx, obj);
    }

    static bool ParseOptions(JSContext* cx, JS::HandleValue arg,
                             std::string& outTitle, bool& outFullScreen,
                             JS::MutableHandleObject outWindowClass, JS::MutableHandleObject outId,
                             bool& outDockSpace, JS::MutableHandleObject outDockSpaceWindowClass,
                             JS::MutableHandleObject outDockSpaceId,
                             ImGuiDockNodeFlags& outDockSpaceFlags,
                             std::string& outError, ImGuiWindowFlags& outFlags, bool& outAlwaysOpen, bool& outNoPadding,
                             JS::MutableHandleObject outMenuBar)
    {
        outError.clear();
        outFullScreen = false;
        outFlags = ImGuiWindowFlags_None;
        outAlwaysOpen = false;
        outNoPadding = false;

        // initialize dockspace outs
        outDockSpace = false;
        // outDockSpaceWindowClass and outDockSpaceId are MutableHandle outputs that will be
        // provided by callers (usually from &JS::RootedObject). We don't assign to them here.
        outDockSpaceFlags = ImGuiDockNodeFlags_None;

        if (!arg.isObject())
        {
            outError = "options must be an object";
            return true;
        }

        JS::RootedObject opts(cx, &arg.toObject());
        if (!JSHelper2::ReadPropOptionalString(cx, opts, "title", outTitle))
        {
            outError = "title must be a string";
            return false;
        }

        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "fullScreen", outFullScreen))
        {
            outError = "fullScreen must be a boolean";
            return false;
        }

        // Read optional UIWindowClass wrapper
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "windowClass", UIWindowClass::Proto, outWindowClass))
        {
            outError = "windowClass must be a UIWindowClass";
            return false;
        }

        // Read optional UIID wrapper for id
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "id", UIID::Proto, outId))
        {
            outError = "id must be a UIID instance";
            return false;
        }

        // Read optional dockSpace boolean
        bool dockSpace = false;
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "dockSpace", dockSpace))
        {
            outError = "dockSpace must be a boolean";
            return false;
        }
        outDockSpace = dockSpace;

        // If dockSpace is true, read dockSpaceWindowClass, dockSpaceId and optionally dockSpaceFlags
        if (dockSpace)
        {
            if (!JSHelper2::ReadPropWrapperObject(cx, opts, "dockSpaceWindowClass", UIWindowClass::Proto,
                                                  outDockSpaceWindowClass))
            {
                outError = "dockSpaceWindowClass must be a UIWindowClass";
                return false;
            }

            if (!JSHelper2::ReadPropWrapperObject(cx, opts, "dockSpaceId", UIID::Proto, outDockSpaceId))
            {
                outError = "dockSpaceId must be a UIID instance";
                return false;
            }

            u32 tmp = ImGuiDockNodeFlags_None;
            if (!JSHelper2::ReadPropOptionalUint32(cx, opts, "dockSpaceFlags", tmp))
            {
                outError = "dockSpaceFlags must be a valid UIDockNodeFlags value";
                return false;
            }
            outDockSpaceFlags = static_cast<ImGuiDockNodeFlags>(tmp);
        }

        u32 tmp = ImGuiWindowFlags_None;
        if (!JSHelper2::ReadPropOptionalUint32(cx, opts, "flags", tmp))
        {
            outError = "flags must be a valid UIWindowFlags value";
            return false;
        }
        outFlags = static_cast<ImGuiWindowFlags>(tmp);

        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "alwaysOpen", outAlwaysOpen))
        {
            outError = "alwaysOpen must be a boolean";
            return false;
        }

        // New: optional noPadding boolean
        if (!JSHelper2::ReadPropOptionalBool(cx, opts, "noPadding", outNoPadding))
        {
            outError = "noPadding must be a boolean";
            return false;
        }

        // New: optional menuBar wrapper
        if (!JSHelper2::ReadPropOptionalWrapperObject(cx, opts, "menuBar", UIMenuBar::Proto, outMenuBar))
        {
            outError = "menuBar must be a UIMenuBar";
            return false;
        }

        return true;
    }


    bool UIWindow::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &UIWindow::Clasp, args))));
        if (!thisObj)
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (argc > 0)
        {
            JS::RootedValue v(cx, args.get(0));
            string parseError;

            // Prepare out-parameters for ParseOptions: use data members where possible so
            // ParseOptions writes directly into the instance's data.
            JS::RootedObject wclassObj(cx);
            JS::RootedObject idObj(cx);
            JS::RootedObject dockClassObj(cx);
            JS::RootedObject dockIdObj(cx);
            JS::RootedObject menuBarObj(cx);

            if (!ParseOptions(cx, v, data->Title, data->FullScreen, &wclassObj, &idObj,
                              data->DockSpace, &dockClassObj, &dockIdObj,
                              data->DockSpaceFlags, parseError, data->Flags, data->AlwaysOpen, data->NoPadding,
                              &menuBarObj))
            {
                JS_ReportErrorUTF8(cx, "UIWindow: %s", parseError.c_str());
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

            // DockSpace, DockSpaceFlags, Flags and AlwaysOpen are written directly
            // into data by ParseOptions where possible. Now set JS object wrappers
            // parsed into rooted temporaries.
            if (dockClassObj)
            {
                data->DockSpaceWindowClass = dockClassObj;
            }
            if (dockIdObj)
            {
                data->DockSpaceId = dockIdObj;
            }

            if (menuBarObj)
            {
                data->MenuBar = menuBarObj;
            }

            // Optional `children` array on the options object
            if (v.isObject())
            {
                JS::RootedObject opts(cx, &v.toObject());
                JS::Heap<JSObject*> childrenHeap{nullptr};
                if (!JSHelper2::ReadPropOptionalArray(cx, opts, "children", childrenHeap))
                {
                    JS_ReportErrorUTF8(cx, "UIWindow: 'children' must be an Array if provided");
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
            // No options provided, use default title
        }

        args.rval().setObject(*thisObj);
        return true;
    }

    bool UIWindow::JSGetWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->WindowClass)
        {
            args.rval().setObject(*data->WindowClass);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSSetWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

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

    bool UIWindow::JSGetId(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIWindow::JSSetId(JSContext* cx, u32 argc, JS::Value* vp)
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

    bool UIWindow::JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setString(JSHelper2::CreateString(cx, data->Title));
        return true;
    }

    bool UIWindow::JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgString(cx, args, 0, data->Title))
        {
            JS_ReportErrorUTF8(cx, "title must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSGetFullScreen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->FullScreen);
        return true;
    }

    bool UIWindow::JSSetFullScreen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->FullScreen))
        {
            JS_ReportErrorUTF8(cx, "title must be a string");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSGetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->AlwaysOpen);
        return true;
    }

    bool UIWindow::JSSetAlwaysOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->AlwaysOpen))
        {
            JS_ReportErrorUTF8(cx, "alwaysOpen must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // Property accessors for isOpen and isCollapsed
    bool UIWindow::JSGetCollapsed(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->IsCollapsed);
        return true;
    }

    bool UIWindow::JSGetOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->IsOpen);
        return true;
    }

    bool UIWindow::JSSetOpen(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->IsOpen))
        {
            JS_ReportErrorUTF8(cx, "open must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // Property accessors for dock space
    bool UIWindow::JSGetDockSpace(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->DockSpace);
        return true;
    }

    bool UIWindow::JSSetDockSpace(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->DockSpace))
        {
            JS_ReportErrorUTF8(cx, "dockSpace must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // Property accessors for dock space window class
    bool UIWindow::JSGetDockSpaceWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->DockSpaceWindowClass)
        {
            args.rval().setObject(*data->DockSpaceWindowClass);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSSetDockSpaceWindowClass(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIWindowClass::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "dockSpaceWindowClass must be a UIWindowClass");
            return false;
        }

        data->DockSpaceWindowClass = obj;
        args.rval().setUndefined();
        return true;
    }

    // Property accessors for dock space id
    bool UIWindow::JSGetDockSpaceId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->DockSpaceId)
        {
            args.rval().setObject(*data->DockSpaceId);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSSetDockSpaceId(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIID::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "dockSpaceId must be a UIID instance");
            return false;
        }

        data->DockSpaceId = obj;
        args.rval().setUndefined();
        return true;
    }

    // Property accessors for dock space flags
    bool UIWindow::JSGetDockSpaceFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setInt32(static_cast<i32>(data->DockSpaceFlags));
        return true;
    }

    bool UIWindow::JSSetDockSpaceFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        u32 tmp;
        if (!JSHelper2::ReadArgUint32(cx, args, 0, tmp))
        {
            JS_ReportErrorUTF8(cx, "dockSpaceFlags must be a number");
            return false;
        }
        data->DockSpaceFlags = static_cast<ImGuiDockNodeFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSGetFlags(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setInt32(static_cast<i32>(data->Flags));
        return true;
    }

    bool UIWindow::JSSetFlags(JSContext* cx, u32 argc, JS::Value* vp)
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
        data->Flags = static_cast<ImGuiWindowFlags>(tmp);
        args.rval().setUndefined();
        return true;
    }

    // New: JS accessors for noPadding
    bool UIWindow::JSGetNoPadding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        args.rval().setBoolean(data->NoPadding);
        return true;
    }

    bool UIWindow::JSSetNoPadding(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (!JSHelper2::ReadArgBool(cx, args, 0, data->NoPadding))
        {
            JS_ReportErrorUTF8(cx, "noPadding must be a boolean");
            return false;
        }

        args.rval().setUndefined();
        return true;
    }

    // New: JS accessors for menuBar
    bool UIWindow::JSGetMenuBar(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        if (data->MenuBar)
        {
            args.rval().setObject(*data->MenuBar);
            return true;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSSetMenuBar(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject obj(cx);
        if (!JSHelper2::ReadArgWrapperObject(cx, args, 0, UIMenuBar::Proto, &obj))
        {
            JS_ReportErrorUTF8(cx, "menuBar must be a UIMenuBar");
            return false;
        }

        data->MenuBar = obj;
        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSFuncRender(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        ImGuiID dockSpaceId = 0;
        ImGuiWindowClass dockSpaceWindowClass;

        if (data->DockSpace)
        {
            auto* idData = UIID::FromObject(data->DockSpaceId)->GetData();
            dockSpaceId = idData->GetID();

            auto* classData = UIWindowClass::FromObject(data->DockSpaceWindowClass)->GetData();
            dockSpaceWindowClass = classData->GetWindowClass();
        }

        if (data->WindowClass)
        {
            auto windowClass = UIWindowClass::FromObject(data->WindowClass)->GetData()->GetWindowClass();
            ImGui::SetNextWindowClass(&windowClass);
        }

        string title;
        if (data->Id)
        {
            auto* udata = UIID::FromObject(data->Id)->GetData();

            title = udata->GetLabelWithID(data->Title);
        }
        else
        {
            title = data->Title;
        }

        // Track whether we pushed a WindowPadding style var so we can pop it reliably
        bool pushedPaddingStyles = false;
        if (data->FullScreen || data->DockSpace || data->NoPadding)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
            pushedPaddingStyles = true;
        }
        bool pushedFullScreenStyles = false;
        if (data->FullScreen)
        {
            ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0f,0.0f});
            pushedFullScreenStyles = true;
        }

        // If AlwaysOpen is true, pass nullptr so the window has no close button and cannot be closed
        bool* openPtr = data->AlwaysOpen ? nullptr : &data->IsOpen;

        auto screenSize = ImGui::GetMainViewport()->Size;

        if (data->FullScreen)
        {
            ImGui::SetNextWindowSize(screenSize);
            ImGui::SetNextWindowPos({0, 0});
        }

        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8, 8});
        auto additionalFlags = data->MenuBar ? ImGuiWindowFlags_MenuBar : ImGuiWindowFlags_None;
        data->IsCollapsed = !ImGui::Begin(title.c_str(), openPtr, data->Flags | additionalFlags | ImGuiWindowFlags_NoCollapse);
        ImGui::PopStyleVar();


        ImVec2 windowSize = ImGui::GetContentRegionAvail();

        // clamp to zero and cast to unsigned
        u32 w = windowSize.x < 0.0f ? 0u : static_cast<u32>(windowSize.x);
        u32 h = windowSize.y < 0.0f ? 0u : static_cast<u32>(windowSize.y);
        data->Extent = uvec2{w, h};

        if (!data->IsCollapsed)
        {
            // call super.render() to render children
            JS::RootedValueArray<0> argv(cx);
            JS::RootedValue rval(cx);

            // If a menuBar is set, call its render() before rendering children
            if (data->MenuBar)
            {
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, 8));
                JS::RootedObject mbObj(cx, data->MenuBar);
                JS::RootedValueArray<0> mbArgs(cx);
                JS::RootedValue mbRval(cx);
                if (!JSHelper2::CallMethod(cx, mbObj, "render", mbArgs, &mbRval))
                {
                    ImGui::End();
                    if (pushedPaddingStyles)
                    {
                        ImGui::PopStyleVar();
                    }
                    if (pushedFullScreenStyles)
                    {
                        ImGui::PopStyleVar(3);
                    }
                    ImGui::PopStyleVar();
                    return false;
                }
                ImGui::PopStyleVar();
            }

            if (!JSHelper2::CallSuperMethod(cx, thisObj, UIContainer::Proto, "render", argv, &rval))
            {
                ImGui::End();
                if (pushedPaddingStyles)
                {
                    ImGui::PopStyleVar();
                }
                if (pushedFullScreenStyles)
                {
                    ImGui::PopStyleVar(3);
                }
                return false;
            }
        }

        ImVec2 avail = ImGui::GetContentRegionAvail();
        if (data->FullScreen)
        {
            avail = screenSize;
        }

        if (!data->IsCollapsed) {
            if (data->DockSpace)
            {
                avail = ImGui::GetContentRegionAvail();

                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {8, 8});
                ImGui::DockSpace(dockSpaceId, avail, data->DockSpaceFlags | ImGuiDockNodeFlags_NoWindowMenuButton, &dockSpaceWindowClass);
                ImGui::PopStyleVar();
            }
        }
        else if (data->DockSpace)
        {
            ImGui::DockSpace(dockSpaceId, {0, 0}, ImGuiDockNodeFlags_KeepAliveOnly, &dockSpaceWindowClass);
        }

        ImGui::End();
        if (pushedPaddingStyles)
        {
            ImGui::PopStyleVar();
        }
        if (pushedFullScreenStyles)
        {
            ImGui::PopStyleVar(3);
        }

        // If the window requested to be brought to front, set focus to its ImGui window
        if (data->BringToFrontRequested)
        {
            ImGui::SetWindowFocus(title.c_str());
            data->BringToFrontRequested = false;
        }

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSFuncBringToFront(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        data->BringToFrontRequested = true;

        args.rval().setUndefined();
        return true;
    }

    bool UIWindow::JSGetExtent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid UIWindow this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();

        // Create a UVec2 wrapper object with the current extent
        auto* wrap = UVec2::Create(cx, data->Extent);
        if (!wrap)
        {
            JS_ReportErrorUTF8(cx, "Failed to create UVec2 object");
            return false;
        }

        JS::RootedObject robj(cx, UVec2::AsObject(wrap));
        args.rval().setObject(*robj);
        return true;
    }

    void UIWindow::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Initialize class with UIContainer's prototype as parent so UIWindow inherits Container behavior
        Proto = {
            cx, JS_InitClass(cx, global, nullptr, UIContainer::Proto, Clasp.name, &Constructor, 0, Properties, Methods,
                             StaticProperties, StaticMethods)
        };

        // Expose ImGuiWindowFlags into the global JS object for convenience
        JS::RootedObject winFlags(cx, JS_NewPlainObject(cx));

        JSHelper2::SetPropertyUint32(cx, winFlags, "None", static_cast<u32>(ImGuiWindowFlags_None));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoTitleBar", static_cast<u32>(ImGuiWindowFlags_NoTitleBar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoResize", static_cast<u32>(ImGuiWindowFlags_NoResize));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoMove", static_cast<u32>(ImGuiWindowFlags_NoMove));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoScrollbar", static_cast<u32>(ImGuiWindowFlags_NoScrollbar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoScrollWithMouse",
                                     static_cast<u32>(ImGuiWindowFlags_NoScrollWithMouse));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoCollapse", static_cast<u32>(ImGuiWindowFlags_NoCollapse));
        JSHelper2::SetPropertyUint32(cx, winFlags, "AlwaysAutoResize",
                                     static_cast<u32>(ImGuiWindowFlags_AlwaysAutoResize));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoBackground", static_cast<u32>(ImGuiWindowFlags_NoBackground));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoSavedSettings",
                                     static_cast<u32>(ImGuiWindowFlags_NoSavedSettings));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoMouseInputs", static_cast<u32>(ImGuiWindowFlags_NoMouseInputs));
        JSHelper2::SetPropertyUint32(cx, winFlags, "MenuBar", static_cast<u32>(ImGuiWindowFlags_MenuBar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "HorizontalScrollbar",
                                     static_cast<u32>(ImGuiWindowFlags_HorizontalScrollbar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoFocusOnAppearing",
                                     static_cast<u32>(ImGuiWindowFlags_NoFocusOnAppearing));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoBringToFrontOnFocus",
                                     static_cast<u32>(ImGuiWindowFlags_NoBringToFrontOnFocus));
        JSHelper2::SetPropertyUint32(cx, winFlags, "AlwaysVerticalScrollbar",
                                     static_cast<u32>(ImGuiWindowFlags_AlwaysVerticalScrollbar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "AlwaysHorizontalScrollbar",
                                     static_cast<u32>(ImGuiWindowFlags_AlwaysHorizontalScrollbar));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoNavInputs", static_cast<u32>(ImGuiWindowFlags_NoNavInputs));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoNavFocus", static_cast<u32>(ImGuiWindowFlags_NoNavFocus));
        JSHelper2::SetPropertyUint32(cx, winFlags, "UnsavedDocument",
                                     static_cast<u32>(ImGuiWindowFlags_UnsavedDocument));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoDocking", static_cast<u32>(ImGuiWindowFlags_NoDocking));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoNav", static_cast<u32>(ImGuiWindowFlags_NoNav));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoDecoration", static_cast<u32>(ImGuiWindowFlags_NoDecoration));
        JSHelper2::SetPropertyUint32(cx, winFlags, "NoInputs", static_cast<u32>(ImGuiWindowFlags_NoInputs));


        JS::RootedValue winFlagsVal(cx, JS::ObjectValue(*winFlags));
        JS_SetProperty(cx, global, "UIWindowFlags", winFlagsVal);
    }
}
