#pragma once

#include "../../../../HS.h"
#include "../UIWidget.h"
#include "../../../JSEngine.h"
#include "../../../JSHelper2.h"

#define HS_TPL_COMPONENT_TYPE f32

#define HS_TPL_TYPE Vec2
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE Vec3
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE Vec4
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE Quat
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#undef HS_TPL_COMPONENT_TYPE
#define HS_TPL_COMPONENT_TYPE i32

#define HS_TPL_TYPE IVec2
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE IVec3
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE IVec4
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#undef HS_TPL_COMPONENT_TYPE
#define HS_TPL_COMPONENT_TYPE u32

#define HS_TPL_TYPE UVec2
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE UVec3
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#define HS_TPL_TYPE UVec4
#include "UIVecField.h.inl"
#undef HS_TPL_TYPE

#undef HS_TPL_COMPONENT_TYPE