#include "ScriptHost.h"

#include "../Application.h"
#include "../Assert.h"
#include "Modules.h"
#include "Tracer.h"
#include "../Log.h"
#include <ranges>

#include "Api/Application.h"

#include "StackFormatter.h"
#include "Api/Dispatch.h"

#include "Init/Bindings.h"


namespace HS::Script
{
    ScriptHost::ScriptHost()
    {
        HS_ASSERT(JS_Init(), "Failed to initialize SpiderMonkey");
    }

    ScriptHost::~ScriptHost()
    {
        Dispose();
        JS_ShutDown();
    }

    void ScriptHost::Initialize()
    {
        HS_ASSERT(m_Context = JS_NewContext(JS::DefaultHeapMaxBytes), "Failed to create SpiderMonkey context");

        HS_ASSERT(js::UseInternalJobQueues(m_Context), "Failed to use internal job queues");

        HS_ASSERT(JS::InitSelfHostedCode(m_Context), "Failed to initialize self-hosted code");

        HS_ASSERT(m_GlobalObject = CreateUnique<JS::RootedObject>(m_Context, CreateGlobalObject(m_Context)),
                  "Failed to create global object");

        m_Realm = CreateUnique<JSAutoRealm>(m_Context, *m_GlobalObject);

        JSRuntime* rt = JS_GetRuntime(m_Context);

        JS::SetModuleResolveHook(rt, JSResolveHook);
        JS::SetModuleDynamicImportHook(rt, JSDynamicImportHook);
        // Register promise rejection tracker
        JS::SetPromiseRejectionTrackerCallback(m_Context, &ScriptHost::PromiseRejectionTracker, this);

        JS_AddExtraGCRootsTracer(m_Context, &ScriptHost::RunTrace, this);

        // NativeApi::Initialize(m_Context, *m_GlobalObject);
        // Initialize grouped bindings
        InitializeCoreBindings(m_Context, *m_GlobalObject);
        InitializeMathBindings(m_Context, *m_GlobalObject);
        InitializeRenderingBindings(m_Context, *m_GlobalObject);
        InitializeAssimpBindings(m_Context, *m_GlobalObject);
        InitializeUIBindings(m_Context, *m_GlobalObject);
    }

    void ScriptHost::Dispose()
    {
        for (auto module : ModuleRegistry | std::views::values)
        {
            delete module;
        }

        ModuleRegistry.clear();

        // Dispose static JS roots before tearing down the context
        DisposeMathBindings();

        if (m_Realm)
        {
            m_Realm.reset();
        }

        if (m_GlobalObject)
        {
            m_GlobalObject.reset();
        }

        if (m_Context)
        {
            JS_DestroyContext(m_Context);
            m_Context = nullptr;
        }
    }

    void ScriptHost::ReportAndClearException()
    {
        JS::ExceptionStack stack(m_Context);

        HS_ASSERT(JS::StealPendingExceptionStack(m_Context, &stack), "Failed to steal pending exception stack");

        JS::ErrorReportBuilder report(m_Context);

        HS_ASSERT(report.init(m_Context, stack, JS::ErrorReportBuilder::WithSideEffects),
                  "Couldn't build error report");

        JS::PrintError(stderr, report, false);
    }

    bool ScriptHost::LoadModule(const path& sourcePath)
    {
        auto mod = JSResolveModule(m_Context, sourcePath);

        if (!mod)
        {
            Log::Error("Failed to resolve module: {0}", sourcePath.string());

            return false;
        }

        auto module = new Module{sourcePath, JS::PersistentRootedObject{m_Context, mod}};

        JS::SetModulePrivate(module->JSObject, JS::PrivateValue(module));
        ModuleRegistry.emplace(sourcePath, module);

        // Resolve imports by loading and compiling additional scripts.
        if (!JS::ModuleLink(m_Context, module->JSObject))
        {
            ReportAndClearException();
            return false;
        }

        // Result value, used for top-level await.
        JS::RootedValue rval(m_Context);

        // Execute the module bytecode.
        if (!JS::ModuleEvaluate(m_Context, module->JSObject, &rval))
        {
            ReportAndClearException();
            return false;
        }

        js::RunJobs(m_Context);

        if (rval.isObject())
        {
            JS::Rooted<JSObject*> evaluationPromise{m_Context, &rval.toObject()};
            if (!JS::ThrowOnModuleEvaluationFailure(
                m_Context, evaluationPromise,
                JS::ModuleErrorBehaviour::ThrowModuleErrorsSync))
            {
                ReportAndClearException();
                return false;
            }
        }

        return true;
    }

    void ScriptHost::Update()
    {
        js::RunJobs(m_Context);
        Api::Dispatch::ProcessFrame(m_Context);
        JS_MaybeGC(m_Context);
    }

    Unique<ScriptHost> ScriptHost::Create()
    {
        return CreateUnique<ScriptHost>();
    }

    void ScriptHost::RunTrace(JSTracer* jsTracer, void* data)
    {
        auto& app = Application::Instance();

        Tracer tracer(jsTracer);

        app.Trace(tracer);
    }

    void ScriptHost::Trace(Tracer tracer)
    {
    }

    JSObject* ScriptHost::CreateGlobalObject(JSContext* cx)
    {
        JS::RealmOptions options;

        static JSClass globalClass = {
            "InsightGlobal",
            JSCLASS_GLOBAL_FLAGS,
            &JS::DefaultGlobalClassOps
        };

        return JS_NewGlobalObject(cx, &globalClass, nullptr, JS::FireOnNewGlobalHook, options);
    }

    void ScriptHost::PromiseRejectionTracker(JSContext* cx, bool mutedErrors, JS::HandleObject promise,
                                             JS::PromiseRejectionHandlingState state, void* data)
    {
        // We only care about unhandled rejections becoming unhandled or handled state changes
        switch (state)
        {
        case JS::PromiseRejectionHandlingState::Unhandled:
            {
                // Updated for new SpiderMonkey API: GetPromiseResult returns JS::Value directly.
                JS::RootedValue reason(cx, JS::GetPromiseResult(promise));
                string logMsg;
                if (!reason.isUndefined())
                {
                    JS::RootedString str(cx, JS::ToString(cx, reason));
                    if (str)
                    {
                        JS::UniqueChars utf8 = JS_EncodeStringToUTF8(cx, str);
                        if (utf8)
                        {
                            logMsg += fmt::format("Unhandled Promise rejection:\n{}", utf8.get());
                        }
                        else
                        {
                            logMsg += "Unhandled Promise rejection:\n<failed to encode string>";
                        }
                    }
                    else
                    {
                        logMsg += "Unhandled Promise rejection:\n<non-string reason>";
                    }

                    // Additionally, if the rejection reason is an object (for example an Error),
                    // try to read its `stack` property and log that as a stack trace.
                    if (reason.isObject())
                    {
                        JS::RootedObject obj(cx, &reason.toObject());
                        JS::RootedValue stackVal(cx);
                        if (JS_GetProperty(cx, obj, "stack", &stackVal) && !stackVal.isUndefined())
                        {
                            JS::RootedString stackStr(cx, JS::ToString(cx, stackVal));
                            if (stackStr)
                            {
                                // Use the overload that accepts a JS string directly
                                std::string pretty = StackFormatter::Format(cx, stackStr);
                                logMsg += fmt::format("\n{}", pretty);
                            }
                        }
                    }
                }
                else
                {
                    logMsg += "Unhandled Promise rejection: <undefined reason>";
                }
                Log::Error("{}", logMsg);
                break;
            }
        case JS::PromiseRejectionHandlingState::Handled:
            // Optional: could log resolution of a previously unhandled rejection
            // Log::Trace("Promise rejection handled after being unhandled");
            break;
        default:
            break;
        }
    }
}
