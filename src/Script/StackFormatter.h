#pragma once

#include <string>

// Forward declarations for SpiderMonkey types to keep header lightweight
struct JSContext;
struct JSString;

namespace HS::Script
{
    // Utility to format JS stack traces (lines like: function@/path/to/file.js:line:col)
    struct StackFormatter
    {
        // Parse and pretty-print the raw JS stack string (UTF-8 C string).
        static std::string Format(const char* rawStack) noexcept;

        // Overload: accept a SpiderMonkey JS string directly (caller provides cx + JSString*).
        // This will encode the JS string to UTF-8 and then format it.
        static std::string Format(JSContext* cx, JSString* stackStr) noexcept;
    };
}
