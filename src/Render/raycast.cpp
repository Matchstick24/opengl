// INCLUDES //

#include "raycast.h"

// MAIN //

namespace Raycast
{
    bool intersect_AABB(const AABB& box, const Ray& ray, float& t_near, float& t_far) 
    {
        t_near = ray.t_min;
        t_far  = ray.t_max;

        for (uint32_t i = 0; i < 3; ++i) 
        {
            float origin = (&ray.origin.x)[i];
            float dir    = (&ray.dir.x)[i];
            float min_B   = (&box.min.x)[i];
            float max_B   = (&box.max.x)[i];

            float inv_dir = 1.0f / dir;
            float t0 = (min_B - origin) * inv_dir;
            float t1 = (max_B - origin) * inv_dir;

            if (inv_dir < 0.0f) std::swap(t0, t1);

            t_near = t0 > t_near ? t0 : t_near;
            t_far  = t1 < t_far  ? t1 : t_far;

            if (t_near > t_far) return false;
        }

        return true;
    }

    bool intersect_triangle(const Ray& ray, const Triangle& tri, float& t, const bool cull_backface) 
    {
        const float EPS = 1e-6f;
        glm::vec3 e1 = tri.v1 - tri.v0;
        glm::vec3 e2 = tri.v2 - tri.v0;

        glm::vec3 p = 
        { 
            ray.dir.y * e2.z - ray.dir.z * e2.y,
            ray.dir.z * e2.x - ray.dir.x * e2.z,            
            ray.dir.x * e2.y - ray.dir.y * e2.x 
        };

        float det = e1.x * p.x + e1.y * p.y + e1.z * p.z;

        if (cull_backface)
        {
            if (det < EPS) return false;
        }
        else
        {  
            if (std::fabs(det) < EPS) return false;
        }

        float invDet = 1.0f / det;

        glm::vec3 tvec = ray.origin - tri.v0;
        float u = (tvec.x * p.x + tvec.y * p.y + tvec.z * p.z) * invDet;
        if (u < 0.0f || u > 1.0f) return false;

        glm::vec3 q = { tvec.y * e1.z - tvec.z * e1.y,
                tvec.z * e1.x - tvec.x * e1.z,
                tvec.x * e1.y - tvec.y * e1.x };

        float v = (ray.dir.x * q.x + ray.dir.y * q.y + ray.dir.z * q.z) * invDet;
        if (v < 0.0f || u + v > 1.0f) return false;

        t = (e2.x * q.x + e2.y * q.y + e2.z * q.z) * invDet;

        return t > ray.t_min && t < ray.t_max;
    }

    void Mesh_BVH::build() 
    {
        prim_indices.resize(triangles.size());

        for (uint32_t i = 0; i < (uint32_t)triangles.size(); i++)
        {
            prim_indices[i] = i;
        }

        nodes.clear();
        nodes.reserve(triangles.size() * 2);

        build_recursive(0, triangles.size());
    }

    uint32_t Mesh_BVH::build_recursive(uint32_t start, uint32_t end)
    {
        BVH_Node node;
        AABB bounds;

        for (int i = start; i < end; ++i) 
        {
            const Triangle& tri = triangles[prim_indices[i]];

            bounds.grow(tri.v0);
            bounds.grow(tri.v1);
            bounds.grow(tri.v2);
        }

        node.bounds = bounds;

        uint32_t count = end - start;

        if (count <= LEAF_REQUIREMENT) 
        {
            node.start = start;
            node.count = count;

            uint32_t index = (uint32_t)nodes.size();
            nodes.push_back(node);

            return index;
        }

        glm::vec3 extent = bounds.max - bounds.min;

        uint32_t axis = (extent.y > extent.x && extent.y > extent.z) ? 1 :
                    (extent.z > extent.x && extent.z > extent.y) ? 2 : 0;

        uint32_t mid = start + (end - start) / 2;
        if (mid <= start) mid = start + 1;
        if (mid >= end)  mid = end - 1;

        std::nth_element(prim_indices.begin() + start, prim_indices.begin() + mid, prim_indices.begin() + end, [&](uint32_t a, uint32_t b) 
        {
            const Triangle& triangle_a = triangles[a];
            const Triangle& triangle_b = triangles[b];
            
            glm::vec3 cut_a = (triangle_a.v0 + triangle_a.v1 + triangle_a.v2) * (1.0f / 3.0f);
            glm::vec3 cut_b = (triangle_b.v0 + triangle_b.v1 + triangle_b.v2) * (1.0f / 3.0f);

            return (&cut_a.x)[axis] < (&cut_b.x)[axis];
        });

        uint32_t index = (uint32_t)nodes.size();
        nodes.push_back(node);

        uint32_t left  = build_recursive(start, mid);
        uint32_t right = build_recursive(mid, end);

        nodes[index].left  = left;
        nodes[index].right = right;

        return index;
    }

    bool Mesh_BVH::intersect(const Ray& ray, float& out_t, uint32_t& out_prim, const bool cull_backface) const
    {
        out_t = ray.t_max;
        out_prim = UINT32_MAX;

        if (nodes.empty())
        {
            return false;
        }   

        uint32_t stack[64];
        uint32_t stack_pointer = 0;
        stack[stack_pointer++] = 0;

        bool hit = false;

        while (stack_pointer) 
        {
            uint32_t index = stack[--stack_pointer];
            const BVH_Node& node = nodes[index];

            float t_near, t_far;

            if (!intersect_AABB(node.bounds, ray, t_near, t_far) || t_near > out_t)
            {
                continue;
            }

            if (node.count > 0) // leaf //
            {
                for (uint32_t i = 0; i < node.count; ++i) 
                {
                    uint32_t prim_index = prim_indices[node.start + i];
                    float t;

                    if (intersect_triangle(ray, triangles[prim_index], t, cull_backface) && t < out_t) 
                    {
                        out_t = t;
                        out_prim = prim_index;
                        hit = true;
                    }
                }

            } else 
            {
                stack[stack_pointer++] = node.left;
                stack[stack_pointer++] = node.right;
            }
        }

        return hit;
    }

    void Scene_BVH::build() 
    {
        instances_indices.resize(instances.size());

        for (uint32_t i = 0; i < (uint32_t)instances.size(); i++)
        {
            instances_indices[i] = i;
        }

        for (Instance& inst : instances) 
        {
            const AABB& local = inst.mesh->bvh.nodes[0].bounds;
            AABB world_bounds;

            for (uint32_t x = 0; x < 2; x++)
            for (uint32_t y = 0; y < 2; y++)
            for (uint32_t z = 0; z < 2; z++) 
            {
                glm::vec3 point = 
                {
                    x ? local.max.x : local.min.x,
                    y ? local.max.y : local.min.y,
                    z ? local.max.z : local.min.z
                };

                world_bounds.grow(glm::vec3(inst.transform * glm::vec4(point, 1.0f)));
            }

            inst.world_bounds = world_bounds;
        }

        nodes.clear();
        nodes.reserve(instances.size() * 2);

        build_recursive(0, instances.size());
    }

    uint32_t Scene_BVH::build_recursive(uint32_t start, uint32_t end) 
    {
        Scene_BVH_Node node;
        AABB bounds;

        for (uint32_t i = start; i < end; i++) 
        {
            const Instance& inst = instances[instances_indices[i]];
            bounds.grow(inst.world_bounds.min, inst.world_bounds.max);
        }
        
        uint32_t count = end - start;
        node.bounds = bounds;

        if (count <= LEAF_REQUIREMENT_SCENE) 
        {
            node.start = start;
            node.count = count;

            uint32_t index = (uint32_t)nodes.size();
            nodes.push_back(node);

            return index;
        }

        glm::vec3 extent = bounds.max - bounds.min;

        uint32_t axis = (extent.y > extent.x && extent.y > extent.z) ? 1 :
                        (extent.z > extent.x && extent.z > extent.y) ? 2 : 0;
        
        uint32_t mid = start + (end - start) / 2;
        if (mid <= start) mid = start + 1;
        if (mid >= end)  mid = end - 1;

        std::nth_element(instances_indices.begin() + start, instances_indices.begin() + mid, instances_indices.begin() + end, [&](uint32_t a, uint32_t b) 
        {
            const AABB& A = instances[a].world_bounds;
            const AABB& B = instances[b].world_bounds;

            glm::vec3 cut_a = (A.min + A.max) * 0.5f;
            glm::vec3 cut_b = (B.min + B.max) * 0.5f;

            return (&cut_a.x)[axis] < (&cut_b.x)[axis];
        });

        uint32_t index = (uint32_t)nodes.size();
        nodes.push_back(node);

        uint32_t left  = build_recursive(start, mid);
        uint32_t right = build_recursive(mid, end);

        nodes[index].left  = left;
        nodes[index].right = right;

        return index;
    }

    bool Scene_BVH::intersect(const Ray& world_ray, Hit& out_hit, const bool cull_backface) 
    {
        out_hit.t = world_ray.t_max;
        out_hit.instance_index = UINT32_MAX;
        out_hit.prim_index = UINT32_MAX;

        if (nodes.empty())
        {
            return false;
        } 

        uint32_t stack[64];
        uint32_t stack_pointer = 0;
        stack[stack_pointer++] = 0;

        bool hit = false;

        while (stack_pointer) 
        {
            uint32_t index = stack[--stack_pointer];

            const Scene_BVH_Node& node = nodes[index];
            float t_near, t_far;

            if (!intersect_AABB(node.bounds, world_ray, t_near, t_far) || t_near > out_hit.t)
            {
                continue;
            }

            if (node.count > 0) // leaf //
            {
                for (uint32_t i = 0; i < node.count; i++) 
                {
                    uint32_t instance_index = instances_indices[node.start + i];
                    Instance& inst = instances[instance_index];

                    float t_nearI, t_farI;

                    if (!intersect_AABB(inst.world_bounds, world_ray, t_nearI, t_farI) || t_nearI > out_hit.t)
                    {
                        continue;
                    }

                    Ray local_ray;

                    local_ray.origin = glm::vec3(inst.inv_transform * glm::vec4(world_ray.origin, 1.0f));
                    local_ray.dir    = glm::vec3(inst.inv_transform * glm::vec4(world_ray.dir, 0.0f));
                    local_ray.t_min  = world_ray.t_min;
                    local_ray.t_max  = world_ray.t_max;

                    float t;
                    uint32_t prim;

                    if (inst.mesh->bvh.intersect(local_ray, t, prim, cull_backface)) 
                    {
                        if (t < out_hit.t) 
                        {
                            out_hit.t = t;
                            out_hit.instance_index = instance_index;
                            out_hit.prim_index = prim;
                            hit = true;
                        }
                    }
                }

            } else 
            {
                stack[stack_pointer++] = node.left;
                stack[stack_pointer++] = node.right;
            }
        }

        return hit;
    }
    
    void Mesh_Type::make_from_meshdata(const std::vector<Vertex_Data_Type>& vertices, const std::vector<unsigned int>& indices)
    {
        bvh.triangles.clear();

        for (unsigned int i = 0; i < indices.size(); i += 3)
        {
            bvh.triangles.push_back({
                vertices.at(indices[i + 0]).position,
                vertices.at(indices[i + 1]).position,
                vertices.at(indices[i + 2]).position,
            });
        }
    }

}