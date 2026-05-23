#pragma once

// INCLUDES //

#include "glad/glad.h"
#include "Opengl/shader.h"
#include "Render/mesh_type.h"
#include "Utils/ECS/ecs.h"

// SETTINGS //

constexpr uint32_t DEFAULT_EXPECTED_INSTANCES = 10;

// MAIN //

class MeshRenderer
{
    public:

        MeshRenderer(uint32_t vao, uint32_t indices_size, MeshType* mesh_type, uint32_t expected_instances = DEFAULT_EXPECTED_INSTANCES);
        ~MeshRenderer();

        // FUNCTIONS //

        void Draw(); // Assumes you already called and set up shader and its uniforms //

        void Rebuild_GPU_Instances();
        void Update_All_Instances(ECS::Manager& ecs);

        // VARIABLES //
        
        MeshType* mesh_type_ptr;
   
    private:

        // FUNCTIONS //

        void Copy_Instances_To_Gpu();

        // VARIABLES //

        struct Instance_GPU
        {
            glm::mat4 transform;
            glm::vec4 colour;
        };

        std::vector<Instance_GPU> cpu_instances;
        Instance_GPU* gpu_instance_ptr;

        uint32_t ssbo = 0;
        uint32_t mesh_vao = 0;
        uint32_t mesh_indices_size = 0;
        uint32_t gpu_instances_capacity = 0;
};