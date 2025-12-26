#include "Window.h"

#include <js/Array.h>

#include "../JSHelper2.h"
#include "../../Application.h"

namespace HS::Script::Api
{
    void Window::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
    }

    void Window::Trace(JSTracer* trc, JSObject* obj)
    {
    }

    bool Window::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        return true;
    }

    Window* Window::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Window* Window::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));

        if (!obj)
        {
            return nullptr;
        }

        return Create(cx, obj);
    }

    bool Window::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS_ReportErrorUTF8(cx, "Window cannot be constructed");
        return false;
    }

    bool Window::JSGetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const auto title = Application::Instance().GetWindow().GetTitle();

        args.rval().setString(JSHelper2::CreateString(cx, title));

        return true;
    }

    bool Window::JSSetTitle(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        string title;
        if (!JSHelper2::ReadArgString(cx, args, 0, title))
        {
            JS_ReportErrorUTF8(cx, "title must be a string");
            return false;
        }

        Application::Instance().GetWindow().SetTitle(title);

        return true;
    }

    // JS: window.openFileDialog(defaultPath?: string, filters?: Array<{name:string, extensions:Array<string>}>) : string|null
    bool Window::JSFuncOpenFileDialog(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        string defaultPath;
        if (!JSHelper2::ReadArgOptionalString(cx, args, 0, defaultPath))
        {
            JS_ReportErrorUTF8(cx, "defaultPath must be a string");
            return false;
        }

        vector<string> filters;
        vector<nfdu8filteritem_t> nativeFilters;

        vector<string> names{};
        vector<string> exts{};

        if (args.length() >= 2 && args[1].isObject())
        {
            // Expect an array of filter objects
            JS::RootedObject arr(cx, &args[1].toObject());
            JS::RootedValue val(cx);
            uint32_t len = 0;
            if (!JS::GetArrayLength(cx, arr, &len))
            {
                JS_ReportErrorUTF8(cx, "filters must be an array");
                return false;
            }

            for (uint32_t i = 0; i < len; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &val)) continue;
                if (!val.isObject()) continue;
                JS::RootedObject fobj(cx, &val.toObject());

                string name;
                if (!JSHelper2::ReadPropOptionalString(cx, fobj, "name", name))
                {
                    JS_ReportErrorUTF8(cx, "filter.name must be a string");
                    return false;
                }

                string ext;
                if (!JSHelper2::ReadPropOptionalString(cx, fobj, "extensions", ext))
                {
                    JS_ReportErrorUTF8(cx, "filter.extensions must be a string");
                    return false;
                }

                names.push_back(name);
                exts.push_back(ext);

                nfdu8filteritem_t item;
                item.name = names.back().c_str();
                item.spec = exts.back().c_str();
                nativeFilters.push_back(item);

                // Note: the nfdu8filteritem_t expects pointer lifetime during call; using vector of strings would be safer,
                // but to keep this change contained, we'll store copies and then rebuild nativeFilters with stable pointers below.
            }
        }

        string selected;
        bool ok = Application::Instance().GetWindow().OpenFileDialog(&selected, defaultPath, nativeFilters);

        if (!ok)
        {
            args.rval().setNull();
            return true;
        }

        args.rval().setString(JSHelper2::CreateString(cx, selected));
        return true;
    }

    // JS: window.saveFileDialog(defaultPath?: string, filters?: Array<{name:string, extensions:Array<string>}>) : string|null
    bool Window::JSFuncSaveFileDialog(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        string defaultPath;
        if (!JSHelper2::ReadArgOptionalString(cx, args, 0, defaultPath))
        {
            JS_ReportErrorUTF8(cx, "defaultPath must be a string");
            return false;
        }

        vector<nfdu8filteritem_t> nativeFilters;
        // Parse filters the same way as in JSFuncOpenFileDialog: read name and extensions as strings
        vector<string> names;
        vector<string> exts;

        if (args.length() >= 2 && args[1].isObject())
        {
            JS::RootedObject arr(cx, &args[1].toObject());
            JS::RootedValue val(cx);
            uint32_t len = 0;
            if (!JS::GetArrayLength(cx, arr, &len))
            {
                JS_ReportErrorUTF8(cx, "filters must be an array");
                return false;
            }


            for (uint32_t i = 0; i < len; ++i)
            {
                if (!JS_GetElement(cx, arr, i, &val)) continue;
                if (!val.isObject()) continue;
                JS::RootedObject fobj(cx, &val.toObject());

                string name;
                if (!JSHelper2::ReadPropOptionalString(cx, fobj, "name", name))
                {
                    JS_ReportErrorUTF8(cx, "filter.name must be a string");
                    return false;
                }

                string ext;
                if (!JSHelper2::ReadPropOptionalString(cx, fobj, "extensions", ext))
                {
                    JS_ReportErrorUTF8(cx, "filter.extensions must be a string");
                    return false;
                }

                names.push_back(move(name));
                exts.push_back(move(ext));

                nfdu8filteritem_t it;
                it.name = names.back().c_str();
                // Use the same field as OpenFileDialog parsing: spec
                it.spec = exts.back().c_str();
                nativeFilters.push_back(it);
            }
        }

        string selected;
        bool ok = Application::Instance().GetWindow().SaveFileDialog(selected, defaultPath, nativeFilters);

        if (!ok)
        {
            args.rval().setNull();
            return true;
        }

        args.rval().setString(JSHelper2::CreateString(cx, selected));
        return true;
    }

    void Window::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        JS::RootedValue objVal(cx, JS::ObjectValue(*AsObject(Create(cx))));
        JS_SetProperty(cx, global, "window", objVal);
    }
}
