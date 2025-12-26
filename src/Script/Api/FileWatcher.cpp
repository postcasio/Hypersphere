#include "FileWatcher.h"

#include "../JSHelper2.h"
#include "../../Application.h"
#include "WatchHandle.h"

#include <efsw/efsw.hpp>

namespace HS::Script::Api
{
    void FileWatcher::Finalize(JS::GCContext* gcx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        if (data)
        {
            data->OnEvent = nullptr;
            data->Watcher.reset();
            delete data;
            JS::SetReservedSlot(obj, DataSlot, JS::UndefinedValue());
        }
        (void)gcx;
    }

    void FileWatcher::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data && data->OnEvent)
        {
            JS::TraceEdge(trc, &data->OnEvent, "FileWatch::OnEvent");
        }
    }

    bool FileWatcher::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{});
        return true;
    }

    FileWatcher* FileWatcher::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    FileWatcher* FileWatcher::Create(JSContext* cx)
    {
        JS::RootedObject obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool FileWatcher::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);

        if (!args.isConstructing())
        {
            JS_ReportErrorUTF8(cx, "FileWatch must be constructed with new");
            return false;
        }

        JS::RootedObject options(cx);
        if (!JSHelper2::ReadArgObject(cx, args, 0, &options))
        {
            JS_ReportErrorUTF8(cx, "FileWatch: first argument must be an options object");
            return false;
        }

        JS::Heap<JSObject*> cb{nullptr};
        if (!JSHelper2::ReadPropOptionalFunction(cx, options, "onEvent", cb))
        {
            JS_ReportErrorUTF8(cx, "FileWatch: options.onEvent must be a function");
            return false;
        }
        if (!cb)
        {
            JS_ReportErrorUTF8(cx, "FileWatch: options.onEvent is required");
            return false;
        }

        JS::RootedObject thisObj(cx, JS_NewObjectForConstructor(cx, &Clasp, args));
        if (!thisObj) return false;

        auto* inst = Create(cx, thisObj);
        if (!inst) return false;

        auto* data = inst->GetData();
        data->OnEvent = cb;

        // Create native watcher with callback that marshals into JS.
        data->Watcher = HS::FileWatcher::Create([cx, fn = JS::Heap<JSObject*>{cb.get()}](const string& dir,
                                                                                       const string& filename,
                                                                                       efsw::Action action,
                                                                                       const string& oldFilename) mutable
        {
            // Note: This callback is assumed to run on the main JS thread.
            // If efsw calls from a background thread, this MUST be queued onto the JS thread.
            JS::RootedValueArray<4> argv(cx);
            argv[0].setString(JSHelper2::CreateString(cx, dir));
            argv[1].setString(JSHelper2::CreateString(cx, filename));
            argv[2].setInt32(static_cast<i32>(action));
            argv[3].setString(JSHelper2::CreateString(cx, oldFilename));

            JS::RootedValue rval(cx);
            if (!JSHelper2::CallFunction(cx, JS::RootedObject(cx, fn.get()), argv, &rval))
            {
                HS::Application::Instance().GetScriptHost().ReportAndClearException();
            }
        });

        args.rval().setObject(*thisObj);
        return true;
    }

    bool FileWatcher::JSFuncAddWatch(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        string dir;
        if (!JSHelper2::ReadArgString(cx, args, 0, dir))
        {
            JS_ReportErrorUTF8(cx, "FileWatch.addWatch: first argument must be a string directory");
            return false;
        }

        bool recursive = false;
        if (!JSHelper2::ReadArgBool(cx, args, 1, recursive))
        {
            JS_ReportErrorUTF8(cx, "FileWatch.addWatch: second argument must be a boolean recursive");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (!data->Watcher)
        {
            JS_ReportErrorUTF8(cx, "FileWatch.addWatch: native watcher not initialized");
            return false;
        }

        const auto id = data->Watcher->AddWatch(dir, recursive);
        auto* handle = WatchHandle::Create(cx, id);
        if (!handle) return false;

        JS::RootedObject handleObj(cx, WatchHandle::AsObject(handle));
        args.rval().setObject(*handleObj);
        return true;
    }

    bool FileWatcher::JSFuncRemoveWatch(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        JS::RootedObject handleObj(cx);
        if (!JSHelper2::ReadArgObject(cx, args, 0, &handleObj) || !JSHelper2::InstanceOf(cx, handleObj, WatchHandle::Proto))
        {
            JS_ReportErrorUTF8(cx, "FileWatch.removeWatch: argument must be a WatchHandle");
            return false;
        }

        auto* handle = WatchHandle::FromObject(handleObj);
        const auto id = handle->GetData()->Id;

        auto* data = FromObject(thisObj)->GetData();
        if (data->Watcher)
            data->Watcher->RemoveWatch(id);

        args.rval().setUndefined();
        return true;
    }

    bool FileWatcher::JSFuncStart(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (data->Watcher)
            data->Watcher->StartWatching();

        args.rval().setUndefined();
        return true;
    }

    bool FileWatcher::JSFuncProcessEvents(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        (void)argc;

        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (data->Watcher)
            data->Watcher->ProcessEvents();

        args.rval().setUndefined();
        return true;
    }

    bool FileWatcher::JSGetOnEvent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (!data->OnEvent)
        {
            args.rval().setNull();
            return true;
        }

        args.rval().setObject(*data->OnEvent);
        return true;
    }

    bool FileWatcher::JSSetOnEvent(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        if (!thisObj || !JSHelper2::InstanceOf(cx, thisObj, Proto))
        {
            JS_ReportErrorUTF8(cx, "Invalid FileWatch this object");
            return false;
        }

        auto* data = FromObject(thisObj)->GetData();
        if (!JSHelper2::ReadSetterArgOptionalFunction(cx, args, 0, data->OnEvent))
        {
            JS_ReportErrorUTF8(cx, "FileWatch.onEvent must be a function or undefined");
            return false;
        }

        // Update native callback as well.
        if (data->Watcher)
        {
            auto fn = JS::Heap<JSObject*>{data->OnEvent.get()};
            data->Watcher->SetCallback([cx, fn](const string& dir, const string& filename,
                                               efsw::Action action, const string& oldFilename) mutable
            {
                if (!fn) return;

                JS::RootedValueArray<4> argv(cx);
                argv[0].setString(JSHelper2::CreateString(cx, dir));
                argv[1].setString(JSHelper2::CreateString(cx, filename));
                argv[2].setInt32(static_cast<i32>(action));
                argv[3].setString(JSHelper2::CreateString(cx, oldFilename));

                JS::RootedValue rval(cx);
                if (!JSHelper2::CallFunction(cx, JS::RootedObject(cx, fn.get()), argv, &rval))
                {
                    HS::Application::Instance().GetScriptHost().ReportAndClearException();
                }
            });
        }

        args.rval().setUndefined();
        return true;
    }

    void FileWatcher::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        // Ensure WatchHandle is registered first.
        WatchHandle::Initialize(cx, global);

        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 1, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Create global enum object mapping efsw::Action values.
        JS::RootedObject actionObj(cx, JS_NewPlainObject(cx));
        if (actionObj)
        {
            JS_DefineProperty(cx, actionObj, "Add", static_cast<i32>(efsw::Actions::Add), JSPROP_ENUMERATE);
            JS_DefineProperty(cx, actionObj, "Delete", static_cast<i32>(efsw::Actions::Delete), JSPROP_ENUMERATE);
            JS_DefineProperty(cx, actionObj, "Modified", static_cast<i32>(efsw::Actions::Modified), JSPROP_ENUMERATE);
            JS_DefineProperty(cx, actionObj, "Moved", static_cast<i32>(efsw::Actions::Moved), JSPROP_ENUMERATE);

            JS::RootedValue actionVal(cx, JS::ObjectValue(*actionObj));
            JSHelper2::SetPropertyValue(cx, global, "FileWatchAction", actionVal);
        }
    }
}

