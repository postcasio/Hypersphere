#pragma once

#include "../JSEngineInit.h"

namespace HS::Script
{
    // Grouped binding initialization and disposal functions
    void InitializeCoreBindings(JSContext* cx, JS::RootedObject& global);
    void DisposeCoreBindings();

    void InitializeMathBindings(JSContext* cx, JS::RootedObject& global);
    void DisposeMathBindings();

    void InitializeRenderingBindings(JSContext* cx, JS::RootedObject& global);
    void DisposeRenderingBindings();

    void InitializeAssimpBindings(JSContext* cx, JS::RootedObject& global);
    void DisposeAssimpBindings();

    void InitializeUIBindings(JSContext* cx, JS::RootedObject& global);
    void DisposeUIBindings();
}
