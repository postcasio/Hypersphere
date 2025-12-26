#include "Bindings.h"

#include "../Api/Application.h"
#include "../Api/Console.h"
#include "../Api/Window.h"
#include "../Api/Crypto.h"
#include "../Api/Subprocess.h"
#include "../Api/File.h"
#include "../Api/TextEncoder.h"
#include "../Api/TextDecoder.h"
#include "../Api/Job.h"
#include "../Api/Dispatch.h"
#include "../Api/FileWatcher.h"

namespace HS::Script
{
    void InitializeCoreBindings(JSContext* cx, JS::RootedObject& global)
    {
        Api::Application::Initialize(cx, global);
        Api::Console::Initialize(cx, global);
        Api::Window::Initialize(cx, global);
        Api::Crypto::Initialize(cx, global);
        Api::File::Initialize(cx, global);
        Api::Subprocess::Initialize(cx, global);
        Api::TextEncoder::Initialize(cx, global);
        Api::TextDecoder::Initialize(cx, global);
        Api::Job::Initialize(cx, global);
        Api::Dispatch::Initialize(cx, global);
        Api::FileWatcher::Initialize(cx, global);
    }

    void DisposeCoreBindings()
    {
        // Core disposals handled elsewhere if needed
    }
}
