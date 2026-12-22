#pragma once
#include "Transform.h"
#include "Lights.h"
#include "RenderObject.h"
#include "Skybox.h"
#include "Camera.h"
#include "Instancing.h"
#include "Terrain.h"
#include "UIObject.h"
#include "WindSettings.h"

class GameScene {

public:
    std::vector<Handle> activeWorldHandles = {};
    std::vector<Handle> activeUIHandles = {};

    SlotMap<Transform> transforms = SlotMap<Transform>();
    SlotMap<RenderObject> renderObjects = SlotMap<RenderObject>();
    SlotMap<UIObject> uiObjects = SlotMap<UIObject>();

    std::vector<InstanceBuffer> instancedBuffers = {};

    SlotMap<VegetationBuffer> vegetationBuffers = {};

    Camera camera = {};
    Skybox skybox = {};
    Terrain terrain = {};
    WindSettings windSettings {};

    std::vector<SunLight> sunLights {};
    std::vector<PointLight> pointLights {};
    std::vector<SpotLight> spotLights {};


    vec4 backgroundColor = {0.8f, 0.5f, 0.76f, 1.0f};
    vec4 ambientLightColor = {1.0f, 0.9f, 0.9f, 0.05f};

    Transform& GetTransformForObject(ObjectHandle& objectHandle);


    /**
     * Creates a new RenderObject and assigns a renderSubMesh with a given mesh and shader
     * @param name Name of the object
     * @param hMesh Handle for existing mesh
     * @param shaderHandle Handle to the shader used
     * @return handle to the new RenderObject
     */
    ObjectHandle NewObject_SingleSubMesh(const char* name, MeshHandle hMesh, vec3 position, vec3 rotation, vec3 scale, ShaderHandle shaderHandle);
    ObjectHandle NewObject_SingleSubMesh(const char *name, Handle hMesh, vec3 position, Handle hMaterial);

    Transform& GetCameraTransform();
};
