#pragma once

#include "JSEngineInit.h"
#include "Modules.h"
#include "Tracer.h"
#include "../HS.h"
#include "js/Promise.h"

namespace HS::Script
{

    class ScriptHost
    {
    public:
        ScriptHost();
        ~ScriptHost();

        void Initialize();
        void Dispose();

        void ReportAndClearException();
        bool LoadModule(const path& sourcePath);

        [[nodiscard]] JSContext* GetContext() { return m_Context; }
        void Update();
        static Unique<ScriptHost> Create();

        static inline map<std::string, Module*> ModuleRegistry{};
        static void RunTrace(JSTracer* tracer, void* data);
        void Trace(Tracer tracer);
        // Added callback for promise rejection tracking
        static void PromiseRejectionTracker(JSContext* cx, bool mutedErrors, JS::HandleObject promise, JS::PromiseRejectionHandlingState state, void* data);

    private:
        JSObject* CreateGlobalObject(JSContext* cx);
        JSContext* m_Context = nullptr;
        Unique<JS::RootedObject> m_GlobalObject = nullptr;
        Unique<JSAutoRealm> m_Realm = nullptr;
    };
}
