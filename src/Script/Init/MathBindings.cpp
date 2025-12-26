#include "Bindings.h"

#include "../Api/Math/Vec3.h"
#include "../Api/Math/Vec2.h"
#include "../Api/Math/Vec4.h"
#include "../Api/Math/Quat.h"
#include "../Api/Math/Mat3.h"
#include "../Api/Math/Mat4.h"

#include "../Api/Math/IVec2.h"
#include "../Api/Math/IVec3.h"
#include "../Api/Math/IVec4.h"
#include "../Api/Math/UVec2.h"
#include "../Api/Math/UVec3.h"
#include "../Api/Math/UVec4.h"

namespace HS::Script
{
    void InitializeMathBindings(JSContext* cx, JS::RootedObject& global)
    {
        Api::Vec3::Initialize(cx, global);
        Api::Vec2::Initialize(cx, global);
        Api::Vec4::Initialize(cx, global);
        Api::Quat::Initialize(cx, global);
        Api::Mat3::Initialize(cx, global);
        Api::Mat4::Initialize(cx, global);

        // Integer vector classes
        Api::IVec2::Initialize(cx, global);
        Api::IVec3::Initialize(cx, global);
        Api::IVec4::Initialize(cx, global);
        Api::UVec2::Initialize(cx, global);
        Api::UVec3::Initialize(cx, global);
        Api::UVec4::Initialize(cx, global);
    }

    void DisposeMathBindings()
    {
        Api::Vec2::Dispose();
        Api::Vec3::Dispose();
        Api::Vec4::Dispose();
        Api::IVec2::Dispose();
        Api::IVec3::Dispose();
        Api::IVec4::Dispose();
        Api::UVec2::Dispose();
        Api::UVec3::Dispose();
        Api::UVec4::Dispose();
    }
}
