#include "VecUtils.h"

#include "Vec2.h"
#include "Vec3.h"
#include "Vec4.h"
#include "IVec2.h"
#include "IVec3.h"
#include "IVec4.h"
#include "UVec2.h"
#include "UVec3.h"
#include "UVec4.h"

#include <js/Array.h>

namespace HS::Script::Api {

static void ReportTypeError(JSContext* cx, const char* name) {
    JS_ReportErrorUTF8(cx, "%s expects numbers or appropriate vector objects", name);
}

bool VecUtils::ReadFloatComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<float>& out)
{
    JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
    out.clear();
    out.reserve(maxComponents);

    if (args.length() == 0) {
        // Return zero-initialized components
        out.assign(static_cast<size_t>(maxComponents), 0.0f);
        return true;
    }

    if (args.length() == 1 && args[0].isNumber()) {
        float v = static_cast<float>(args[0].toNumber());
        out.assign(static_cast<size_t>(maxComponents), v);
        return true;
    }

    for (unsigned i = 0; i < args.length(); ++i) {
        if (static_cast<int>(out.size()) >= maxComponents) break;
        const JS::Value& av = args[i];
        if (av.isNumber()) {
            out.push_back(static_cast<float>(av.toNumber()));
        } else if (av.isObject()) {
            JS::RootedObject obj(cx, &av.toObject());
            const JSClass* cls = JS::GetClass(obj);
            if (cls == &Vec2::Clasp) {
                auto* wrap = Vec2::FromObject(obj);
                vec2 v = wrap->GetData()->Value;
                float tmp[2] = {v.x, v.y};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec3::Clasp) {
                auto* wrap = Vec3::FromObject(obj);
                vec3 v = wrap->GetData()->Value;
                float tmp[3] = {v.x, v.y, v.z};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec4::Clasp) {
                auto* wrap = Vec4::FromObject(obj);
                vec4 v = wrap->GetData()->Value;
                float tmp[4] = {v.x, v.y, v.z, v.w};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec2::Clasp) {
                auto* wrap = IVec2::FromObject(obj);
                ivec2 v = wrap->GetData()->Value;
                float tmp[2] = {static_cast<float>(v.x), static_cast<float>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec3::Clasp) {
                auto* wrap = IVec3::FromObject(obj);
                ivec3 v = wrap->GetData()->Value;
                float tmp[3] = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec4::Clasp) {
                auto* wrap = IVec4::FromObject(obj);
                ivec4 v = wrap->GetData()->Value;
                float tmp[4] = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z), static_cast<float>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec2::Clasp) {
                auto* wrap = UVec2::FromObject(obj);
                uvec2 v = wrap->GetData()->Value;
                float tmp[2] = {static_cast<float>(v.x), static_cast<float>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec3::Clasp) {
                auto* wrap = UVec3::FromObject(obj);
                uvec3 v = wrap->GetData()->Value;
                float tmp[3] = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec4::Clasp) {
                auto* wrap = UVec4::FromObject(obj);
                uvec4 v = wrap->GetData()->Value;
                float tmp[4] = {static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z), static_cast<float>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else {
                JS_ReportErrorUTF8(cx, "Vec expects numbers or Vec/IVec/UVec objects");
                return false;
            }
        } else {
            JS_ReportErrorUTF8(cx, "Vec expects numbers or Vec/IVec/UVec objects");
            return false;
        }
    }

    if (static_cast<int>(out.size()) < maxComponents) {
        JS_ReportErrorUTF8(cx, "Vec requires total components to be at least %d", maxComponents);
        return false;
    }

    return true;
}

bool VecUtils::ReadIntComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<int>& out)
{
    JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
    out.clear();
    out.reserve(maxComponents);

    if (args.length() == 0) {
        out.assign(static_cast<size_t>(maxComponents), 0);
        return true;
    }

    if (args.length() == 1 && args[0].isNumber()) {
        int v = static_cast<int>(args[0].toNumber());
        out.assign(static_cast<size_t>(maxComponents), v);
        return true;
    }

    for (unsigned i = 0; i < args.length(); ++i) {
        if (static_cast<int>(out.size()) >= maxComponents) break;
        const JS::Value& av = args[i];
        if (av.isNumber()) {
            out.push_back(static_cast<int>(av.toNumber()));
        } else if (av.isObject()) {
            JS::RootedObject obj(cx, &av.toObject());
            const JSClass* cls = JS::GetClass(obj);
            if (cls == &IVec2::Clasp) {
                auto* wrap = IVec2::FromObject(obj);
                ivec2 v = wrap->GetData()->Value;
                int tmp[2] = {v.x, v.y};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec3::Clasp) {
                auto* wrap = IVec3::FromObject(obj);
                ivec3 v = wrap->GetData()->Value;
                int tmp[3] = {v.x, v.y, v.z};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec4::Clasp) {
                auto* wrap = IVec4::FromObject(obj);
                ivec4 v = wrap->GetData()->Value;
                int tmp[4] = {v.x, v.y, v.z, v.w};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec2::Clasp) {
                auto* wrap = Vec2::FromObject(obj);
                vec2 v = wrap->GetData()->Value;
                int tmp[2] = {static_cast<int>(v.x), static_cast<int>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec3::Clasp) {
                auto* wrap = Vec3::FromObject(obj);
                vec3 v = wrap->GetData()->Value;
                int tmp[3] = {static_cast<int>(v.x), static_cast<int>(v.y), static_cast<int>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec4::Clasp) {
                auto* wrap = Vec4::FromObject(obj);
                vec4 v = wrap->GetData()->Value;
                int tmp[4] = {static_cast<int>(v.x), static_cast<int>(v.y), static_cast<int>(v.z), static_cast<int>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec2::Clasp) {
                auto* wrap = UVec2::FromObject(obj);
                uvec2 v = wrap->GetData()->Value;
                int tmp[2] = {static_cast<int>(v.x), static_cast<int>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec3::Clasp) {
                auto* wrap = UVec3::FromObject(obj);
                uvec3 v = wrap->GetData()->Value;
                int tmp[3] = {static_cast<int>(v.x), static_cast<int>(v.y), static_cast<int>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec4::Clasp) {
                auto* wrap = UVec4::FromObject(obj);
                uvec4 v = wrap->GetData()->Value;
                int tmp[4] = {static_cast<int>(v.x), static_cast<int>(v.y), static_cast<int>(v.z), static_cast<int>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else {
                JS_ReportErrorUTF8(cx, "IVec expects numbers or IVec/Vec/UVec objects");
                return false;
            }
        } else {
            JS_ReportErrorUTF8(cx, "IVec expects numbers or IVec/Vec/UVec objects");
            return false;
        }
    }

    if (static_cast<int>(out.size()) < maxComponents) {
        JS_ReportErrorUTF8(cx, "IVec requires total components to be at least %d", maxComponents);
        return false;
    }

    return true;
}

bool VecUtils::ReadUintComponents(JSContext* cx, u32 argc, JS::Value* vp, int maxComponents, std::vector<uint32_t>& out)
{
    JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
    out.clear();
    out.reserve(maxComponents);

    if (args.length() == 0) {
        out.assign(static_cast<size_t>(maxComponents), 0u);
        return true;
    }

    if (args.length() == 1 && args[0].isNumber()) {
        uint32_t v = static_cast<uint32_t>(args[0].toNumber());
        out.assign(static_cast<size_t>(maxComponents), v);
        return true;
    }

    for (unsigned i = 0; i < args.length(); ++i) {
        if (static_cast<int>(out.size()) >= maxComponents) break;
        const JS::Value& av = args[i];
        if (av.isNumber()) {
            out.push_back(static_cast<uint32_t>(av.toNumber()));
        } else if (av.isObject()) {
            JS::RootedObject obj(cx, &av.toObject());
            const JSClass* cls = JS::GetClass(obj);
            if (cls == &UVec2::Clasp) {
                auto* wrap = UVec2::FromObject(obj);
                uvec2 v = wrap->GetData()->Value;
                uint32_t tmp[2] = {v.x, v.y};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec3::Clasp) {
                auto* wrap = UVec3::FromObject(obj);
                uvec3 v = wrap->GetData()->Value;
                uint32_t tmp[3] = {v.x, v.y, v.z};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &UVec4::Clasp) {
                auto* wrap = UVec4::FromObject(obj);
                uvec4 v = wrap->GetData()->Value;
                uint32_t tmp[4] = {v.x, v.y, v.z, v.w};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec2::Clasp) {
                auto* wrap = Vec2::FromObject(obj);
                vec2 v = wrap->GetData()->Value;
                uint32_t tmp[2] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec3::Clasp) {
                auto* wrap = Vec3::FromObject(obj);
                vec3 v = wrap->GetData()->Value;
                uint32_t tmp[3] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y), static_cast<uint32_t>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &Vec4::Clasp) {
                auto* wrap = Vec4::FromObject(obj);
                vec4 v = wrap->GetData()->Value;
                uint32_t tmp[4] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y), static_cast<uint32_t>(v.z), static_cast<uint32_t>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec2::Clasp) {
                auto* wrap = IVec2::FromObject(obj);
                ivec2 v = wrap->GetData()->Value;
                uint32_t tmp[2] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 2; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec3::Clasp) {
                auto* wrap = IVec3::FromObject(obj);
                ivec3 v = wrap->GetData()->Value;
                uint32_t tmp[3] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y), static_cast<uint32_t>(v.z)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 3; ++ci) out.push_back(tmp[ci]);
            } else if (cls == &IVec4::Clasp) {
                auto* wrap = IVec4::FromObject(obj);
                ivec4 v = wrap->GetData()->Value;
                uint32_t tmp[4] = {static_cast<uint32_t>(v.x), static_cast<uint32_t>(v.y), static_cast<uint32_t>(v.z), static_cast<uint32_t>(v.w)};
                int remaining = maxComponents - static_cast<int>(out.size());
                for (int ci = 0; ci < remaining && ci < 4; ++ci) out.push_back(tmp[ci]);
            } else {
                JS_ReportErrorUTF8(cx, "UVec expects numbers or UVec/Vec/IVec objects");
                return false;
            }
        } else {
            JS_ReportErrorUTF8(cx, "UVec expects numbers or UVec/Vec/IVec objects");
            return false;
        }
    }

    if (static_cast<int>(out.size()) < maxComponents) {
        JS_ReportErrorUTF8(cx, "UVec requires total components to be at least %d", maxComponents);
        return false;
    }

    return true;
}

} // namespace HS::Script::Api
