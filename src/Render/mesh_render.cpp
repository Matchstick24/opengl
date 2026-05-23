// INCLUDES //

#include "mesh_render.h"

// MAIN //

MeshRenderer::MeshRenderer(uint32_t vao, uint32_t indices_size, MeshType* mesh_type, uint32_t expected_instances) : mesh_type_ptr(mesh_type)
{
    mesh_vao = vao;
    mesh_indices_size = indices_size;
    cpu_instances.reserve(expected_instances);
}

MeshRenderer::~MeshRenderer()
{
    if (ssbo == 0)
    {
        return;
    }

    glUnmapNamedBuffer(ssbo);
    glDeleteBuffers(1, &ssbo);
}

void MeshRenderer::Draw() // Assumes you already called and set up shader and its uniforms //
{
    if (ssbo == 0)
    {
        return;
    }

    glBindVertexArray(mesh_vao);
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo); // binding point 0 //

    /* Example in shader :
    
        layout(std430, binding = 0) buffer InstanceBuffer 
        {
            InstanceData instances[];
        };
    
    */

    glDrawElementsInstanced(
        GL_TRIANGLES,
        mesh_indices_size,
        GL_UNSIGNED_INT,
        0,
        cpu_instances.size()
    );
}

void MeshRenderer::Rebuild_GPU_Instances()
{
    size_t new_size_bytes = cpu_instances.size() * sizeof(Instance_GPU);
    unsigned int new_ssbo = 0;

    glCreateBuffers(1, &new_ssbo);

    glNamedBufferStorage(
        new_ssbo,
        new_size_bytes,
        nullptr,
        GL_MAP_WRITE_BIT |
        GL_MAP_PERSISTENT_BIT |
        GL_MAP_COHERENT_BIT
    );

    Instance_GPU* new_gpu_ptr = (Instance_GPU*)glMapNamedBufferRange(
        new_ssbo,
        0,
        new_size_bytes,
        GL_MAP_WRITE_BIT |
        GL_MAP_PERSISTENT_BIT |
        GL_MAP_COHERENT_BIT
    );

    if (ssbo != 0)
    {
        glUnmapNamedBuffer(ssbo);
        glDeleteBuffers(1, &ssbo);
    }

    ssbo = new_ssbo;
    gpu_instance_ptr = new_gpu_ptr;

    Copy_Instances_To_Gpu();
}

void MeshRenderer::Update_All_Instances(ECS::Manager& ecs)
{
    cpu_instances.clear();

    ecs.each<TransformComponent, ColourComponent, RenderMeshComponent>([&]
    (   ECS::EntityID entity,
        TransformComponent& transform_comp,
        ColourComponent& colour_comp,
        RenderMeshComponent& render_mesh_comp
    ){
        if (render_mesh_comp.mesh_type != mesh_type_ptr)
        {
            return;
        }

        Instance_GPU gpu_instance;
        gpu_instance.transform = transform_comp.transform;
        gpu_instance.colour    = colour_comp.colour;

        cpu_instances.push_back(gpu_instance);
    });

    if (cpu_instances.size() > gpu_instances_capacity)
    {
        gpu_instances_capacity = cpu_instances.size();
        Rebuild_GPU_Instances();
        return;
    }

    Copy_Instances_To_Gpu();
}

void MeshRenderer::Copy_Instances_To_Gpu()
{
    memcpy(gpu_instance_ptr, cpu_instances.data(), cpu_instances.size() * sizeof(Instance_GPU));
}