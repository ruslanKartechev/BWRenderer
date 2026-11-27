#include "GameScene.h"

#include "Engine.h"
#include "GraphicsGL.h"


Transform& GameScene::GetCameraTransform() {
    return transforms.GetItemRef(camera.transformHandle);
}

Transform& GameScene::GetTransformForObject(Handle& objectHandle) {
    RenderObject& obj = renderObjects.GetItemRef(objectHandle);
    return transforms.GetItemRef(obj.hTransform);
}

/**
 * Creates a new RenderObject and assigns a renderSubMesh with a given mesh and shader
 * @param name Name of the object
 * @param hMesh Handle for existing mesh
 * @param hMaterial Handle to the material used
 * @return handle to the new RenderObject
 */
ObjectHandle GameScene::NewObject_SingleSubMesh(const char *name,
    Handle hMesh,
    vec3 position,
    vec3 rotation,
    vec3 scale,
    Handle hMaterial)
{
    Handle handleTransform{};
    Transform& tr = transforms.GetNewObjectAndHandle(handleTransform);

    Transform_Init(tr);
    Transform_SetLocalScaleVec(tr, scale);
    Transform_SetLocalPositionVec(tr, position);
    Transform_SetRotationEulerVec(tr, rotation);

    ObjectHandle hObj{};
    RenderObject& obj = renderObjects.GetNewObjectAndHandle(hObj);
    obj.hTransform = handleTransform;
    obj.AppendNewMeshAndShader(hMesh, hMaterial);
    GL_AllocateGraphicsForObject(obj, Engine::Self()->assetManager);

    obj.SetName(name);
    return hObj;
}

/**
 * Creates a new RenderObject and assigns a renderSubMesh with a given mesh and shader
 * @param name Name of the object
 * @param hMesh Handle for existing mesh
 * @param hMaterial Handle to the material used
 * @return handle to the new RenderObject
 */
ObjectHandle GameScene::NewObject_SingleSubMesh(const char *name,
    Handle hMesh,
    vec3 position,
    Handle hMaterial)
{
    Handle handleTransform{};
    Transform& tr = transforms.GetNewObjectAndHandle(handleTransform);

    Transform_Init(tr);
    Transform_SetLocalPositionVec(tr, position);
    ObjectHandle hObj{};
    RenderObject& obj = renderObjects.GetNewObjectAndHandle(hObj);
    obj.hTransform = handleTransform;
    obj.AppendNewMeshAndShader(hMesh, hMaterial);
    GL_AllocateGraphicsForObject(obj, Engine::Self()->assetManager);

    obj.SetName(name);
    return hObj;
}



