// INCLUDES //

#include "Utils/math.h"
#include "Render/mesh_type.h"

// STRUCTS //

struct TransformComponent
{
    glm::mat4 transform;
};

struct ColourComponent
{
    glm::vec4 colour;
};

struct RenderMeshComponent
{
    MeshType* mesh_type;
};

// COMPONENT IDS //

enum class ComponentTypeID : size_t
{
    TransformComponent,
    ColourComponent,
    RenderMeshComponent
};

template<typename Component>
constexpr size_t get_ComponentTypeID()
{
    static_assert(sizeof(Component) == 0,
        "Missing get_ComponentTypeID<> specialization for this component type.");
    return 0;
}

template<>
constexpr size_t get_ComponentTypeID<TransformComponent>()
{
    return static_cast<size_t>(ComponentTypeID::TransformComponent);
}

template<>
constexpr size_t get_ComponentTypeID<ColourComponent>()
{
    return static_cast<size_t>(ComponentTypeID::ColourComponent);
}

template<>
constexpr size_t get_ComponentTypeID<RenderMeshComponent>()
{
    return static_cast<size_t>(ComponentTypeID::RenderMeshComponent);
}