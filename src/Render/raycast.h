#pragma once

// INCLUDES //

#include "mesh_type.h"
#include "Utils/math.h"

#include <algorithm>
#include <cstdint>
#include <vector>

// SETTINGS //

constexpr uint32_t LEAF_REQUIREMENT = 4;
constexpr uint32_t LEAF_REQUIREMENT_SCENE = 2;

// MAIN //

namespace Raycast
{
    // STRUCTS //

    struct Ray 
    {
        glm::vec3 origin;
        glm::vec3 dir;

        float t_min = 0.001f;
        float t_max = std::numeric_limits<float>::infinity();
    };

    struct Triangle
    {
        glm::vec3 v0;
        glm::vec3 v1;
        glm::vec3 v2;
    };

    struct Hit 
    {
        float t;
        uint32_t instance_index;
        uint32_t prim_index;
    };

    struct AABB 
    {
        glm::vec3 min; 
        glm::vec3 max;

        AABB() 
        {
            float inf = std::numeric_limits<float>::infinity();
            min = { inf,  inf,  inf};
            max = {-inf, -inf, -inf};
        }

        void grow(const glm::vec3& point) 
        {
            min = glm::min(min, point);
            max = glm::max(max, point);
        }

        void grow(const glm::vec3& Min, const glm::vec3& Max) 
        {
            grow(Min);
            grow(Max);
        }
    };

    struct BVH_Node 
    {
        AABB bounds;
        
        uint32_t left  = UINT32_MAX;
        uint32_t right = UINT32_MAX;

        uint32_t start = 0;   // index into primitives //
        uint32_t count = 0;   // leaf if count more than 0 //
    };

    bool intersect_AABB(const AABB& box, const Ray& ray, float& t_near, float& t_far);
    bool intersect_triangle(const Ray& ray, const Triangle& tri, float& t, const bool cull_backface = false);

    struct Mesh_BVH 
    {
        std::vector<Triangle> triangles;
        std::vector<uint32_t> prim_indices;
        std::vector<BVH_Node> nodes;

        void build();
        uint32_t build_recursive(uint32_t start, uint32_t end);
        bool intersect(const Ray& ray, float& out_t, uint32_t& out_prim, const bool cull_backface = false) const;

    };

    struct Mesh_Type 
    {
        Mesh_BVH bvh;
        
        void make_from_meshdata(const std::vector<Vertex_Data_Type>& vertices, const std::vector<unsigned int>& indices);
    };

    struct Instance 
    {
        const Mesh_Type* mesh = nullptr;
        AABB world_bounds;

        glm::mat4 transform;
        glm::mat4 inv_transform;

        void set_transform(glm::mat4 new_transform)
        {
            transform = new_transform;
            inv_transform = glm::inverse(new_transform);
        }
    };

    struct Scene_BVH_Node 
    {
        AABB bounds;

        uint32_t left  = UINT32_MAX;
        uint32_t right = UINT32_MAX;

        uint32_t start = 0;
        uint32_t count = 0; // leaf if > 0 //
    };

    struct Scene_BVH 
    {
        std::vector<Instance>   instances;
        std::vector<uint32_t>   instances_indices;
        std::vector<Scene_BVH_Node> nodes;

        void build();
        uint32_t build_recursive(uint32_t start, uint32_t end);
        bool intersect(const Ray& world_ray, Hit& out_hit, const bool cull_backface = false);
    };


}