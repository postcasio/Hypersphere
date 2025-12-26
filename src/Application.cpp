#include "Application.h"

#include "FileSystem.h"
#include "Log.h"
#include "Time.h"
#include "Render/Command.h"

namespace HS
{
    Application::Application()
    {
    }

    void Application::Initialize()
    {
        m_Window = m_RenderContext.Initialize({
            "Hypersphere",
            {1280, 720},
            {
                .Extent = vec2{1280, 720},
                .Resizable = true,
                .EventCallback = [](Event& event)
                {
                    // Handle events here
                },
                .Title = "Hypersphere",
                .CaptureMouse = false
            }
        });

        m_ScriptHost->Initialize();
    }

    void Application::Dispose()
    {
        m_ScriptHost->Dispose();
    }

    void Application::Run(vector<string> arguments)
    {
        // switch current dir to arguments[1]
        if (arguments.size() > 1)
        {
            if (FileSystem::FileExists(arguments[1]) && FileSystem::IsDirectory(arguments[1]))
            {
                Log::Info("Changing working directory to: {}", arguments[1].c_str());

                std::filesystem::current_path(arguments[1]);
            }
            else
            {
                Log::Warn("Provided path does not exist or is not a directory: {}", arguments[1].c_str());
            }
        }

        Log::Info("Current Directory: {}", std::filesystem::current_path().c_str());

        Initialize();

        m_ScriptHost->LoadModule("src/main.js");

        while (m_Window->IsOpen())
        {
            Frame();
        }

        // Drain any last callbacks
        m_AsyncFS.ExecutePending();

        m_RenderContext.WaitIdle();

        Dispose();
    }

    void Application::Trace(Script::Tracer tracer)
    {
        m_ScriptHost->Trace(tracer);
    }

    void Application::Frame()
    {
        f32 delta = Time::Update();

        m_RenderContext.BeginFrame();
        Update(delta);

        ImGui::ShowDemoWindow();
        Render();
    }

    void Application::Update(f32 delta)
    {
        m_Window->Update();
        // Execute any callbacks that were posted to run on the main thread
        m_AsyncFS.ExecutePending();
        m_ScriptHost->Update();

        if (m_OnUpdate)
        {
            m_OnUpdate(delta);
        }
    }

    void Application::Render()
    {
        Render::Command::BeginFrame();

        if (m_OnRender)
        {
            m_OnRender();
        }

        Render::Command::EndFrame();
    }
}
