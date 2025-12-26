#pragma once

#include "Log.h"
#include <stdexcept>
#include <string>

#define HS_ASSERT(condition, ...)                               \
    do {                                                        \
        if (!(condition)) {                                     \
            HS::Log::Error(__VA_ARGS__);                        \
            throw std::runtime_error(fmt::format(__VA_ARGS__)); \
        }                                                       \
    } while (false)
