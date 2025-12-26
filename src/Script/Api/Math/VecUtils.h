#pragma once

#include "../../../HS.h"
#include <vector>
#include <cstdint>
#include <js/Value.h>

namespace HS::Script::Api {

class VecUtils {
public:
    // Read components as floats (returned via out parameter) from JS args. Accepts numeric args and any Vec/IVec/UVec objects
    // maxComponents: how many components to collect (2/3/4)
    // out: out parameter filled with components on success
    // returns true on success; false on error (error reported to JS already)
    static bool ReadFloatComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<float>& out);

    // Read components as ints
    static bool ReadIntComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<int>& out);

    // Read components as unsigned ints
    static bool ReadUintComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<uint32_t>& out);
};

} // namespace HS::Script::Api
