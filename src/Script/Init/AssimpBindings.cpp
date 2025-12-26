#include "Bindings.h"

#include "../Api/Assimp/AiScene.h"
#include "../Api/Assimp/AiMesh.h"
#include "../Api/Assimp/AiNode.h"
#include "../Api/Assimp/AiMaterial.h"
#include "../Api/Assimp/AiFace.h"
#include "../Api/Assimp/AiTexture.h"

namespace HS::Script
{
    void InitializeAssimpBindings(JSContext* cx, JS::RootedObject& global)
    {
        Api::AiNode::Initialize(cx, global);
        Api::AiFace::Initialize(cx, global);
        Api::AiMesh::Initialize(cx, global);
        Api::AiTexture::Initialize(cx, global);
        Api::AiMaterial::Initialize(cx, global);
        Api::AiScene::Initialize(cx, global);
    }

    void DisposeAssimpBindings()
    {
        // No-op: individual Dispose functions handled where necessary.
    }
}
