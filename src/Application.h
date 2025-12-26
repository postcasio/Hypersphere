#pragma once

#include "HS.h"
#include "Object.h"
#include "Window.h"
#include "Script/ScriptHost.h"
#include "Render/Context.h"
#include "AsyncFileSystem.h"

namespace HS
{
    class Application : public Object
    {
    public:
        Application();
        ~Application() override = default;

        void Initialize();
        void Dispose();
        void Run(vector<string> arguments);
        void Trace(Script::Tracer tracer);

        [[nodiscard]] static Application& Instance()
        {
            if (!s_Instance)
            {
                s_Instance = new Application();
            }

            return *s_Instance;
        }

        [[nodiscard]] Script::ScriptHost& GetScriptHost() const
        {
            return *m_ScriptHost;
        }

        [[nodiscard]] Window& GetWindow() const
        {
            return *m_Window;
        }

        [[nodiscard]] Render::Context& GetRenderContext()
        {
            return m_RenderContext;
        }

        [[nodiscard]] AsyncFileSystem& GetAsyncFileSystem() { return m_AsyncFS; }

        void Frame();
        void Update(f32 delta);
        void Render();

        void OnRender(std::function<void()> func) { m_OnRender = std::move(func); }
        void OnUpdate(std::function<void(f32)> func) { m_OnUpdate = std::move(func); }

    private:
        static inline Application* s_Instance;

        Unique<Script::ScriptHost> m_ScriptHost = Script::ScriptHost::Create();
        Unique<Window> m_Window;

        Render::Context m_RenderContext;
        AsyncFileSystem m_AsyncFS{};

        std::function<void()> m_OnRender{};
        std::function<void(f32)> m_OnUpdate{};
    };
}
