#include "Subprocess.h"
#include "File.h"

#include "../JSHelper2.h"
#include <subprocess.h>

namespace HS::Script::Api
{
    void Subprocess::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = inst->GetData();

        // release references to child file wrappers
        data->StdIn = nullptr;
        data->StdOut = nullptr;
        data->StdErr = nullptr;

        // attempt to join/cleanup process
        if (data->Running)
        {
            int rval = 0;
            subprocess_join(&data->Proc, &rval);
            data->Proc = {};
            data->Running = false;
        }
    }

    void Subprocess::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        if (data->StdIn)
        {
            JS::TraceEdge(trc, &data->StdIn, "Subprocess::StdIn");
        }
        if (data->StdOut)
        {
            JS::TraceEdge(trc, &data->StdOut, "Subprocess::StdOut");
        }
        if (data->StdErr)
        {
            JS::TraceEdge(trc, &data->StdErr, "Subprocess::StdErr");
        }
    }

    bool Subprocess::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        auto* data = new Data();
        inst->SetData(data);
        return true;
    }

    Subprocess* Subprocess::Create(JSContext* cx, JSObject* obj)
    {
        auto* inst = FromObject(obj);
        if (!InitPrivateData(cx, obj)) return nullptr;
        return inst;
    }

    Subprocess* Subprocess::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        return Create(cx, obj);
    }

    bool Subprocess::Constructor(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, AsObject(Create(cx, JS_NewObjectForConstructor(cx, &Clasp, args))));

        // first arg should be array of strings
        JS::RootedObject arr(cx);
        if (!JSHelper2::ReadArgArray(cx, args, 0, &arr))
        {
            JS_ReportErrorUTF8(cx, "first argument must be an array of strings");
            return false;
        }

        // convert to vector<char*>
        vector<string> parts;
        if (!JSHelper2::ReadArgStringArray(cx, args, 0, parts))
        {
            JS_ReportErrorUTF8(cx, "first argument must be an array of strings");
            return false;
        }

        // optional options flag
        u32 options = 0;
        if (args.length() >= 2 && args[1].isInt32())
        {
            options = args[1].toInt32();
        }

        vector<char*> argv;
        argv.reserve(parts.size() + 1);
        // Keep allocated strings alive by copying into a vector<string>
        vector<string> owned = parts;
        for (auto& s : owned)
        {
            argv.push_back(const_cast<char*>(s.c_str()));
        }
        argv.push_back(nullptr);

        auto* data = FromObject(thisObj)->GetData();

        int r = subprocess_create(argv.data(), (int)options, &data->Proc);

        if (r != 0)
        {
            JS_ReportErrorUTF8(cx, "failed to spawn subprocess");
            return false;
        }

        // wrap FILE* handles
        FILE* in = subprocess_stdin(&data->Proc);
        FILE* out = subprocess_stdout(&data->Proc);
        FILE* err = subprocess_stderr(&data->Proc);

        if (in)
        {
            auto* fhInst = File::Create(cx, in);
            data->StdIn = JS::Heap<JSObject*>(File::AsObject(fhInst));
        }
        if (out)
        {
            auto* fhInst = File::Create(cx, out);
            data->StdOut = JS::Heap<JSObject*>(File::AsObject(fhInst));
        }
        if (err)
        {
            auto* fhInst = File::Create(cx, err);
            data->StdErr = JS::Heap<JSObject*>(File::AsObject(fhInst));
        }

        data->Running = true;

        args.rval().setObject(*thisObj);
        return true;
    }

    bool Subprocess::JSFuncJoin(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        auto* inst = FromObject(thisObj);
        auto* data = inst->GetData();

        if (!data->Running)
        {
            JS_ReportErrorUTF8(cx, "process not running");
            return false;
        }

        int code = 0;
        subprocess_join(&data->Proc, &code);
        args.rval().setInt32(code);
        data->Running = false;
        return true;
    }

    // getters/setters for stdin/stdout/stderr
    bool Subprocess::JSGetStdIn(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->StdIn)
        {
            args.rval().setObject(*data->StdIn);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    bool Subprocess::JSSetStdIn(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject fileObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, File::Proto, &fileObj))
        {
            JS_ReportErrorUTF8(cx, "stdin must be a File");
            return false;
        }

        if (fileObj)
        {
            data->StdIn = JS::Heap<JSObject*>{fileObj};
        }
        else
        {
            data->StdIn = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool Subprocess::JSGetStdOut(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->StdOut)
        {
            args.rval().setObject(*data->StdOut);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    bool Subprocess::JSSetStdOut(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject fileObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, File::Proto, &fileObj))
        {
            JS_ReportErrorUTF8(cx, "stdout must be a File");
            return false;
        }

        if (fileObj)
        {
            data->StdOut = JS::Heap<JSObject*>{fileObj};
        }
        else
        {
            data->StdOut = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    bool Subprocess::JSGetStdErr(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        if (data->StdErr)
        {
            args.rval().setObject(*data->StdErr);
        }
        else
        {
            args.rval().setNull();
        }
        return true;
    }

    bool Subprocess::JSSetStdErr(JSContext* cx, u32 argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        auto* data = FromObject(thisObj)->GetData();

        JS::RootedObject fileObj(cx);
        if (!JSHelper2::ReadArgOptionalWrapperObject(cx, args, 0, File::Proto, &fileObj))
        {
            JS_ReportErrorUTF8(cx, "stderr must be a File");
            return false;
        }

        if (fileObj)
        {
            data->StdErr = JS::Heap<JSObject*>{fileObj};
        }
        else
        {
            data->StdErr = JS::Heap<JSObject*>{nullptr};
        }

        args.rval().setUndefined();
        return true;
    }

    void Subprocess::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = { cx, JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods, StaticProperties, StaticMethods) };

        // Create SubprocessOption enum object
        JS::RootedObject opts(cx, JS_NewPlainObject(cx));
        JSHelper2::SetPropertyInt32(cx, opts, "CombinedStdoutStderr", subprocess_option_combined_stdout_stderr);
        JSHelper2::SetPropertyInt32(cx, opts, "InheritEnvironment", subprocess_option_inherit_environment);
        JSHelper2::SetPropertyInt32(cx, opts, "EnableAsync", subprocess_option_enable_async);
        JSHelper2::SetPropertyInt32(cx, opts, "NoWindow", subprocess_option_no_window);
        JSHelper2::SetPropertyInt32(cx, opts, "SearchUserPath", subprocess_option_search_user_path);

        JS::RootedValue optsVal(cx, JS::ObjectValue(*opts));
        JS_SetProperty(cx, global, "SubprocessOption", optsVal);

    }
}
