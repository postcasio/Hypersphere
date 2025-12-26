// filepath: /Users/dominic/CLionProjects/Hypersphere/src/Script/Api/Assimp/AiMaterial.cpp
#include "AiMaterial.h"
#include "AiScene.h"
#include "AiTexture.h"
#include "../../JSHelper.h"
#include <assimp/material.h>
#include <assimp/scene.h>

#include "../../JSHelper2.h"
#include <assimp/Importer.hpp>

namespace HS::Script::Api
{
    void AiMaterial::Finalize(JS::GCContext* /*gcx*/, JSObject* obj)
    {
        delete FromObject(obj)->GetData();
    }

    bool AiMaterial::InitPrivateData(JSContext* cx, JSObject* obj)
    {
        FromObject(obj)->SetData(new Data{
            .Material = nullptr,
            .Importer = Ref<Assimp::Importer>{nullptr}
        });
        return true;
    }

    void AiMaterial::Trace(JSTracer* trc, JSObject* obj)
    {
        auto* data = FromObject(obj)->GetData();
        // No JS-rooted parent scene to trace; material holds native importer ref instead.
    }

    AiMaterial* AiMaterial::Create(JSContext* cx)
    {
        JS::Rooted<JSObject*> obj(cx, JS_NewObjectWithGivenProto(cx, &Clasp, Proto));
        if (!obj) return nullptr;
        auto* wrap = FromObject(obj);

        if (!InitPrivateData(cx, obj)) return nullptr;
        return wrap;
    }

    AiMaterial* AiMaterial::Create(JSContext* cx, const ::aiMaterial* mat, Ref<Assimp::Importer>& importer)
    {
        JS::Rooted<JSObject*> obj(cx, AsObject(Create(cx)));
        if (!obj) return nullptr;

        auto* inst = FromObject(obj);
        auto* data = inst->GetData();
        data->Material = mat; // non-owning pointer; scene owns materials
        data->Importer = importer;
        return inst;
    }

    bool AiMaterial::Constructor(JSContext* cx, unsigned /*argc*/, JS::Value* /*vp*/)
    {
        JS_ReportErrorUTF8(cx, "AiMaterial cannot be constructed directly");
        return false;
    }

    bool AiMaterial::JSGetName(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMaterial this object");
        const ::aiMaterial* mat = FromObject(thisObj)->GetData()->Material;

        const char* nameC = "";
        if (mat)
        {
            aiString name;
            // Try to read standard material name property
            // Use aiMaterial::Get if available; fallback to aiGetMaterialString through the header
            if (AI_SUCCESS == mat->Get(AI_MATKEY_NAME, name))
            {
                nameC = name.C_Str();
            }
            else
            {
                // Fallback: try to find a property named "$mat.name" or empty
                nameC = "";
            }
        }

        JS::RootedString jsstr(cx, JS_NewStringCopyZ(cx, nameC));
        HS_JS_ASSERT(cx, jsstr, "Failed to allocate material name string");
        args.rval().setString(jsstr);
        return true;
    }

    bool AiMaterial::JSFuncGetTextureCount(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());
        HS_JS_ASSERT(cx, thisObj, "Invalid AiMaterial this object");
        const ::aiMaterial* mat = FromObject(thisObj)->GetData()->Material;

        // Require first argument: texture type (integer enum).
        HS_JS_ASSERT(cx, args.length() >= 1 && args.get(0).isNumber(), "GetTextureCount requires (type)");
        int typeInt = args.get(0).toInt32();

        args.rval().setInt32(mat->GetTextureCount(static_cast<aiTextureType>(typeInt)));
        return true;
    }

    // GetTexture(type, index) -> returns object with {path, mapping, uvIndex, blend, op, mapMode, flags}
    bool AiMaterial::JSFuncGetTexture(JSContext* cx, unsigned argc, JS::Value* vp)
    {
        JS::CallArgs args = JS::CallArgsFromVp(argc, vp);
        JS::RootedObject thisObj(cx, args.thisv().toObjectOrNull());

        const ::aiMaterial* mat = FromObject(thisObj)->GetData()->Material;

        i32 typeInt;
        if (!JSHelper2::ReadArgInt32(cx, args, 0, typeInt))
        {
            JS_ReportErrorUTF8(cx, "type must be an aiTextureType");
            return false;
        }

        i32 index;
        if (!JSHelper2::ReadArgInt32(cx, args, 1, index))
        {
            JS_ReportErrorUTF8(cx, "index must be an integer");
            return false;
        }

        aiString path;
        aiTextureMapping mapping = aiTextureMapping_UV;
        unsigned int uvIndex = 0;
        float blend = 0.0f;
        aiTextureOp op = aiTextureOp_Multiply;
        aiTextureMapMode mapMode = aiTextureMapMode_Wrap;
        // `aiMaterial::GetTexture` doesn't provide a flags out-parameter in this Assimp version.
        // Keep a stable JS object shape by emitting a `flags` field with value 0 below.

        // Use Assimp C++ API to query texture info
        if (AI_SUCCESS == const_cast<::aiMaterial*>(mat)->GetTexture(static_cast<aiTextureType>(typeInt), index, &path, &mapping, &uvIndex, &blend, &op, &mapMode))
        {
            // Create an AiTexture wrapper to represent the texture info instead of a plain object
            auto* texWrap = AiTexture::Create(cx, path.C_Str(), mapping, uvIndex, blend, op, mapMode, 0);
            if (!texWrap)
            {
                JS_ReportErrorUTF8(cx, "Failed to create AiTexture wrapper");
                return false;
            }

            JS::RootedObject texObj(cx, AiTexture::AsObject(texWrap));
            args.rval().setObject(*texObj);
            return true;
        }

        JS_ReportErrorUTF8(cx, "Texture not found for given type/index");
        return false;
    }

    void AiMaterial::Initialize(JSContext* cx, const JS::RootedObject& global)
    {
        Proto = {
            cx,
            JS_InitClass(cx, global, nullptr, nullptr, Clasp.name, &Constructor, 0, Properties, Methods,
                         StaticProperties, StaticMethods)
        };

        // Export aiTextureType enum values as a global object (AiTextureType)
        JS::RootedObject texObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, texObj, "None", aiTextureType_NONE);
        JSHelper::SetPropertyInt32(cx, texObj, "Diffuse", aiTextureType_DIFFUSE);
        JSHelper::SetPropertyInt32(cx, texObj, "Specular", aiTextureType_SPECULAR);
        JSHelper::SetPropertyInt32(cx, texObj, "Ambient", aiTextureType_AMBIENT);
        JSHelper::SetPropertyInt32(cx, texObj, "Emissive", aiTextureType_EMISSIVE);
        JSHelper::SetPropertyInt32(cx, texObj, "Height", aiTextureType_HEIGHT);
        JSHelper::SetPropertyInt32(cx, texObj, "Normals", aiTextureType_NORMALS);
        JSHelper::SetPropertyInt32(cx, texObj, "Shininess", aiTextureType_SHININESS);
        JSHelper::SetPropertyInt32(cx, texObj, "Opacity", aiTextureType_OPACITY);
        JSHelper::SetPropertyInt32(cx, texObj, "Displacement", aiTextureType_DISPLACEMENT);
        JSHelper::SetPropertyInt32(cx, texObj, "Lightmap", aiTextureType_LIGHTMAP);
        JSHelper::SetPropertyInt32(cx, texObj, "Reflection", aiTextureType_REFLECTION);
        JSHelper::SetPropertyInt32(cx, texObj, "BaseColor", aiTextureType_BASE_COLOR);
        JSHelper::SetPropertyInt32(cx, texObj, "NormalCamera", aiTextureType_NORMAL_CAMERA);
        JSHelper::SetPropertyInt32(cx, texObj, "EmissionColor", aiTextureType_EMISSION_COLOR);
        JSHelper::SetPropertyInt32(cx, texObj, "Metalness", aiTextureType_METALNESS);
        JSHelper::SetPropertyInt32(cx, texObj, "DiffuseRoughness", aiTextureType_DIFFUSE_ROUGHNESS);
        JSHelper::SetPropertyInt32(cx, texObj, "AmbientOcclusion", aiTextureType_AMBIENT_OCCLUSION);
        JSHelper::SetPropertyInt32(cx, texObj, "Unknown", aiTextureType_UNKNOWN);
        JSHelper::SetPropertyInt32(cx, texObj, "Sheen", aiTextureType_SHEEN);
        JSHelper::SetPropertyInt32(cx, texObj, "Clearcoat", aiTextureType_CLEARCOAT);
        JSHelper::SetPropertyInt32(cx, texObj, "Transmission", aiTextureType_TRANSMISSION);
        JS::RootedValue texVal(cx, JS::ObjectValue(*texObj));
        JS_SetProperty(cx, global, "AiTextureType", texVal);

        // Export mapping enum
        JS::RootedObject mapObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, mapObj, "UV", aiTextureMapping_UV);
        JSHelper::SetPropertyInt32(cx, mapObj, "Sphere", aiTextureMapping_SPHERE);
        JSHelper::SetPropertyInt32(cx, mapObj, "Cylinder", aiTextureMapping_CYLINDER);
        JSHelper::SetPropertyInt32(cx, mapObj, "Box", aiTextureMapping_BOX);
        JSHelper::SetPropertyInt32(cx, mapObj, "Plane", aiTextureMapping_PLANE);
        JSHelper::SetPropertyInt32(cx, mapObj, "Other", aiTextureMapping_OTHER);
        JS::RootedValue mapVal(cx, JS::ObjectValue(*mapObj));
        JS_SetProperty(cx, global, "AiTextureMapping", mapVal);

        // Export map mode
        JS::RootedObject modeObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, modeObj, "Wrap", aiTextureMapMode_Wrap);
        JSHelper::SetPropertyInt32(cx, modeObj, "Clamp", aiTextureMapMode_Clamp);
        JSHelper::SetPropertyInt32(cx, modeObj, "Decal", aiTextureMapMode_Decal);
        JSHelper::SetPropertyInt32(cx, modeObj, "Mirror", aiTextureMapMode_Mirror);
        JS::RootedValue modeVal(cx, JS::ObjectValue(*modeObj));
        JS_SetProperty(cx, global, "AiTextureMapMode", modeVal);

        // Export texture op
        JS::RootedObject opObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, opObj, "Multiply", aiTextureOp_Multiply);
        JSHelper::SetPropertyInt32(cx, opObj, "Add", aiTextureOp_Add);
        JSHelper::SetPropertyInt32(cx, opObj, "Subtract", aiTextureOp_Subtract);
        JSHelper::SetPropertyInt32(cx, opObj, "Divide", aiTextureOp_Divide);
        JSHelper::SetPropertyInt32(cx, opObj, "SmoothAdd", aiTextureOp_SmoothAdd);
        JSHelper::SetPropertyInt32(cx, opObj, "SignedAdd", aiTextureOp_SignedAdd);
        JS::RootedValue opVal(cx, JS::ObjectValue(*opObj));
        JS_SetProperty(cx, global, "AiTextureOp", opVal);

        // Export flags
        JS::RootedObject flagsObj(cx, JS_NewPlainObject(cx));
        JSHelper::SetPropertyInt32(cx, flagsObj, "Invert", aiTextureFlags_Invert);
        JSHelper::SetPropertyInt32(cx, flagsObj, "UseAlpha", aiTextureFlags_UseAlpha);
        JSHelper::SetPropertyInt32(cx, flagsObj, "IgnoreAlpha", aiTextureFlags_IgnoreAlpha);
        JS::RootedValue flagsVal(cx, JS::ObjectValue(*flagsObj));
        JS_SetProperty(cx, global, "AiTextureFlags", flagsVal);
    }
}
