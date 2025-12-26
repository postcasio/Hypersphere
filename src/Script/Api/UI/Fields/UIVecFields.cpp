#include "UIVecFields.h"

#include "../../Math/Vec2.h"
#include "../../Math/Vec3.h"
#include "../../Math/Vec4.h"
#include "../../Math/IVec2.h"
#include "../../Math/IVec3.h"
#include "../../Math/IVec4.h"
#include "../../Math/UVec2.h"
#include "../../Math/UVec3.h"
#include "../../Math/UVec4.h"
#include "../../Math/Quat.h"
#include "../../../../ThirdParty/ImGui.h"

// HS_TPL_WRAPPER_TYPE i.e. Vec2, IVec3
// HS_TPL_NATIVE_TYPE i.e. vec2, ivec3
// HS_TPL_COMPONENT_NATIVE_TYPE i.e. f32, i32
// HS_TPL_COMPONENT_SETTER i.e. setNumber, setInt32
// HS_TPL_COMPONENT_WRAPPER_TYPE i.e. Float, Int32
// HS_TPL_IMGUI_VARIANT Int2


#define HS_TPL_COMPONENT_NATIVE_TYPE f32
#define HS_TPL_COMPONENT_SETTER setNumber
#define HS_TPL_COMPONENT_WRAPPER_TYPE Float
#define HS_TPL_IMGUI_CAST f32

#define HS_TPL_WRAPPER_TYPE Vec2
#define HS_TPL_NATIVE_TYPE vec2
#define HS_TPL_IMGUI_VARIANT Float2
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE Vec3
#define HS_TPL_NATIVE_TYPE vec3
#define HS_TPL_IMGUI_VARIANT Float3
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE Vec4
#define HS_TPL_NATIVE_TYPE vec4
#define HS_TPL_IMGUI_VARIANT Float4
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE Quat
#define HS_TPL_NATIVE_TYPE quat
#define HS_TPL_IMGUI_VARIANT Float4
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#undef HS_TPL_COMPONENT_NATIVE_TYPE
#undef HS_TPL_COMPONENT_SETTER
#undef HS_TPL_COMPONENT_WRAPPER_TYPE
#undef HS_TPL_IMGUI_CAST

#define HS_TPL_COMPONENT_NATIVE_TYPE i32
#define HS_TPL_COMPONENT_SETTER setInt32
#define HS_TPL_COMPONENT_WRAPPER_TYPE Int32
#define HS_TPL_IMGUI_CAST i32

#define HS_TPL_WRAPPER_TYPE IVec2
#define HS_TPL_NATIVE_TYPE ivec2
#define HS_TPL_IMGUI_VARIANT Int2
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE IVec3
#define HS_TPL_NATIVE_TYPE ivec3
#define HS_TPL_IMGUI_VARIANT Int3
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE IVec4
#define HS_TPL_NATIVE_TYPE ivec4
#define HS_TPL_IMGUI_VARIANT Int4
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#undef HS_TPL_COMPONENT_NATIVE_TYPE
#undef HS_TPL_COMPONENT_SETTER
#undef HS_TPL_COMPONENT_WRAPPER_TYPE
#undef HS_TPL_IMGUI_CAST

#define HS_TPL_COMPONENT_NATIVE_TYPE u32
#define HS_TPL_COMPONENT_SETTER setNumber
#define HS_TPL_COMPONENT_WRAPPER_TYPE Uint32
#define HS_TPL_IMGUI_CAST i32

#define HS_TPL_WRAPPER_TYPE UVec2
#define HS_TPL_NATIVE_TYPE uvec2
#define HS_TPL_IMGUI_VARIANT Int2
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE UVec3
#define HS_TPL_NATIVE_TYPE uvec3
#define HS_TPL_IMGUI_VARIANT Int3
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#define HS_TPL_WRAPPER_TYPE UVec4
#define HS_TPL_NATIVE_TYPE uvec4
#define HS_TPL_IMGUI_VARIANT Int4
#include "UIVecField.cpp.inl"
#undef HS_TPL_WRAPPER_TYPE
#undef HS_TPL_NATIVE_TYPE
#undef HS_TPL_IMGUI_VARIANT

#undef HS_TPL_COMPONENT_NATIVE_TYPE
#undef HS_TPL_COMPONENT_SETTER
#undef HS_TPL_COMPONENT_WRAPPER_TYPE
#undef HS_TPL_IMGUI_CAST