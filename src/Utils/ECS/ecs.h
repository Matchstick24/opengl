#ifndef ECS_H
#define ECS_H

// NOTE :: LOOK OVER AND OPTIMISE IN THE FUTURE MAYBE                                     //
// -- OPTIMISE REMOVE IN ARCHETYPE VIA A SPARSE SET (sparse and dense list of entity ids) //

// Archetype style //

// INCLUDES //

#include "hash_table8.hpp" 
#include "components.h"

#include <cassert>

#include <tuple>
#include <iostream>
#include <vector>
#include <bitset>
#include <memory>

//#define ECS_HASH_TABLE 1

#ifdef ECS_HASH_TABLE

namespace ECS 
{
    constexpr size_t MAX_COMPONENTS = 32;

    using Signature = std::bitset<MAX_COMPONENTS>;
    using EntityID  = uint32_t;

    struct IArchetype
    {
        virtual ~IArchetype() = default;
    };

    template <typename... Components>
    struct Archetype : IArchetype
    {
        std::vector<EntityID> entities;
        std::tuple<std::vector<Components>...> component_arrays; // Arrays even though it is a vector //
        emhash8::HashMap<EntityID, size_t> entity_map; 

        void add(EntityID entity, Components... components) 
        {
            entity_map.emplace(entity, entities.size()); 
            entities.push_back(entity);

            (std::get<std::vector<Components>>(component_arrays).push_back(components), ...);
        }

        void reserve(size_t size)
        {
            (std::get<std::vector<Components>>(component_arrays).reserve(size), ...);

            entities.reserve(size);
            entity_map.reserve(size);
        }

        void remove(EntityID entity) 
        {
            auto found = entity_map.find(entity);

            assert(found != entity_map.end());
            if (found == entity_map.end()) // REMOVED IN RELEASE //
                return;
            
            entities[found->second] = entities.back();
            entities.pop_back();

            ([&] 
            {
                auto &array = std::get<std::vector<Components>>(component_arrays);
                array[found->second] = std::move(array.back());
                array.pop_back();
            }(), ...); // All components //
            return;
        }
    };
    
    template <typename Component>
    size_t get_ComponentTypeID()
    {
        static size_t id = []{
            static size_t counter = 0;
            return counter++;
        }();
        return id;
    }

    class Manager
    {
        public:

            template <typename... Components>
            Archetype<Components...>& getArchetype()
            {
                Signature signature;
                (signature.set(get_ComponentTypeID<Components>()), ...);

                auto found = archetypes.find(signature);
                if (found == archetypes.end())
                {
                    auto archetype = std::make_unique<Archetype<Components...>>();
                    auto* ptr = archetype.get();
                    archetypes[signature] = std::move(archetype);
                    return *ptr;
                }

                return *static_cast<Archetype<Components...>*>(archetypes[signature].get());
            }

            template <typename... Components>
            EntityID createEntity(Components... components) 
            {
                EntityID entity = current_entityId;

                auto& archetype = getArchetype<Components...>();
                archetype.add(entity, components...);

                current_entityId++; // Keeps the first as entity 0 //
                return entity;
            }

            template <typename... Components, typename Function>
            // Function(entity, components&...) //
            void each(Function function)
            {
                auto& archetype = getArchetype<Components...>();

                for (size_t i = 0; i < archetype.entities.size(); i++)
                {
                    function(archetype.entities[i], std::get<std::vector<Components>>(archetype.component_arrays)[i]...);
                }
            }

        private:

            EntityID current_entityId = 0;
            emhash8::HashMap<Signature, std::unique_ptr<IArchetype>> archetypes;
    };
}

#elif ECS_SPARSE_SET_WORSE 

namespace ECS 
{
    constexpr size_t MAX_COMPONENTS = 32;

    using Signature = std::bitset<MAX_COMPONENTS>;
    using EntityID  = uint32_t;

    struct IArchetype
    {
        virtual ~IArchetype() = default;
    };

    template <typename... Components>
    struct Archetype : IArchetype
    {
        std::vector<EntityID> entities;
        std::tuple<std::vector<Components>...> component_arrays; // Arrays even though it is a vector //
        std::vector<size_t> entity_map; // Entity -> Dense arrays //

        void add(EntityID entity, Components... components) 
        {
            if (entity >= entity_map.size())
                entity_map.resize(entity + 1, SIZE_MAX);

            size_t index = entities.size();

            entities.push_back(entity);
            entity_map[entity] = index;

            (std::get<std::vector<Components>>(component_arrays).push_back(components), ...);
        }

        void reserve(size_t size)
        {
            (std::get<std::vector<Components>>(component_arrays).reserve(size), ...);

            entities.reserve(size);
            entity_map.resize(size, SIZE_MAX);
        }

        void remove(EntityID entity) // Optimise Look up in the future //
        {
            size_t index = entity_map[entity];
            assert(index != SIZE_MAX);
 
            EntityID last = entities.back();
            entities[index] = last;
            entities.pop_back();

            entity_map[last]   = index; 
            entity_map[entity] = SIZE_MAX;

            ([&] 
            {
                auto &array = std::get<std::vector<Components>>(component_arrays);
                array[index] = std::move(array.back());
                array.pop_back();
            }(), ...); // All components //
            return;
        }
    };
    
    template <typename Component>
    size_t get_ComponentTypeID()
    {
        static size_t id = []{
            static size_t counter = 0;
            return counter++;
        }();
        return id;
    }

    class Manager
    {
        public:

            template <typename... Components>
            Archetype<Components...>& getArchetype()
            {
                Signature signature;
                (signature.set(get_ComponentTypeID<Components>()), ...);

                auto found = archetypes.find(signature);
                if (found == archetypes.end())
                {
                    auto archetype = std::make_unique<Archetype<Components...>>();
                    auto* ptr = archetype.get();
                    archetypes[signature] = std::move(archetype);
                    return *ptr;
                }

                return *static_cast<Archetype<Components...>*>(archetypes[signature].get());
            }

            template <typename... Components>
            EntityID createEntity(Components... components) 
            {
                EntityID entity = current_entityId;

                auto& archetype = getArchetype<Components...>();
                archetype.add(entity, components...);

                current_entityId++; // Keeps the first as entity 0 //
                return entity;
            }

            template <typename... Components, typename Function>
            // Function(entity, components&...) //
            void each(Function function)
            {
                auto& archetype = getArchetype<Components...>();

                for (size_t i = 0; i < archetype.entities.size(); i++)
                {
                    function(archetype.entities[i], std::get<std::vector<Components>>(archetype.component_arrays)[i]...);
                }
            }

        private:

            EntityID current_entityId = 0;
            emhash8::HashMap<Signature, std::unique_ptr<IArchetype>> archetypes;
    };
}

#else // ECS_SPARSE_SET -- only one that sort of has no ordering //

// namespace ECS  // Maybe get rid of the unordered map on top of the paging? //
// {
//     constexpr size_t MAX_COMPONENTS = 32;
//     constexpr size_t PAGE_SIZE      = 64000; // PAGE_SIZE is the for paging of the entity_map in archetype, real size(in bytes) for a page is : PAGE_SIZE * sizeof(size_t) //

//     /* Example for finding(page_number, page_offset):
//      * size_t page_number = entity / PAGE_SIZE;
//      * size_t page_offset = entity % PAGE_SIZE; 
//     */

//     using Signature = std::bitset<MAX_COMPONENTS>;
//     using EntityID  = uint32_t;

//     struct IArchetype
//     {
//         virtual ~IArchetype() = default;
//     };

//     template <typename... Components>
//     struct Archetype : IArchetype
//     {
//         std::vector<EntityID> entities; // Dense array //
//         std::tuple<std::vector<Components>...> component_arrays; // Arrays even though it is a vector //
//         emhash8::HashMap<size_t, std::unique_ptr<std::vector<size_t>>> entity_map; // Entity -> Dense arrays idx , Using Paging //

//         void add(EntityID entity, Components... components) 
//         {
//             size_t page_number = entity / PAGE_SIZE;
//             size_t page_offset = entity % PAGE_SIZE; 

//             if (!entity_map[page_number])
//             {
//                 entity_map[page_number] = std::make_unique<std::vector<size_t>>(PAGE_SIZE, SIZE_MAX);
//             }

//             size_t index = entities.size();
//             entities.push_back(entity);

//             (*entity_map[page_number])[page_offset] = index;
//             (std::get<std::vector<Components>>(component_arrays).push_back(components), ...);
//         }

//         void reserve(size_t size)
//         {
//             (std::get<std::vector<Components>>(component_arrays).reserve(size), ...);

//             entities.reserve(size);
//             entity_map.reserve((size / PAGE_SIZE) + 1);
//         }

//         void remove(EntityID entity) // Optimise Look up in the future //
//         {
//             size_t page_number = entity / PAGE_SIZE;
//             size_t page_offset = entity % PAGE_SIZE; 

//             auto found = entity_map.find(page_number);
//             assert(found != entity_map.end() && found->second);
//             auto &page = *found->second;

//             size_t index = (page)[page_offset];
//             assert(index != SIZE_MAX);
 
//             EntityID last = entities.back();
//             entities[index] = last;
//             entities.pop_back();

//             size_t last_page_number = last / PAGE_SIZE;
//             size_t last_page_offset = last % PAGE_SIZE; 

//             auto last_found = entity_map.find(last_page_number);
//             assert(last_found != entity_map.end() && last_found->second);
//             auto &last_page = *last_found->second;

//             (last_page)[last_page_offset] = index; 
//             (page)[page_offset]           = SIZE_MAX;

//             ([&] 
//             {
//                 auto &array = std::get<std::vector<Components>>(component_arrays);
//                 array[index] = std::move(array.back());
//                 array.pop_back();
//             }(), ...); // All components //
//             return;
//         }
//     };
    
//     template <typename Component>
//     size_t get_ComponentTypeID()
//     {
//         static size_t id = []{
//             static size_t counter = 0;
//             return counter++;
//         }();
//         return id;
//     }

//     class Manager
//     {
//         public:

//             template <typename... Components>
//             Archetype<Components...>& getArchetype()
//             {
//                 Signature signature;
//                 (signature.set(get_ComponentTypeID<Components>()), ...);

//                 auto found = archetypes.find(signature);
//                 if (found == archetypes.end())
//                 {
//                     auto archetype = std::make_unique<Archetype<Components...>>();
//                     auto* ptr = archetype.get();
//                     archetypes[signature] = std::move(archetype);
//                     return *ptr;
//                 }

//                 return *static_cast<Archetype<Components...>*>(archetypes[signature].get());
//             }

//             template <typename... Components>
//             EntityID createEntity(Components... components) 
//             {
//                 EntityID entity = current_entityId;

//                 auto& archetype = getArchetype<Components...>();
//                 archetype.add(entity, components...);

//                 current_entityId++; // Keeps the first as entity 0 //
//                 return entity;
//             }

//             template <typename... Components, typename Function>
//             // Function(entity, components&...) //
//             void each(Function function)
//             {
//                 auto& archetype = getArchetype<Components...>();

//                 for (size_t i = 0; i < archetype.entities.size(); i++)
//                 {
//                     function(archetype.entities[i], std::get<std::vector<Components>>(archetype.component_arrays)[i]...);
//                 }
//             }

//         private:

//             EntityID current_entityId = 0;
//             emhash8::HashMap<Signature, std::unique_ptr<IArchetype>> archetypes;
//     };
// }

namespace ECS  
{
    constexpr size_t MAX_COMPONENTS = 32;
    constexpr size_t PAGE_SIZE      = 64000;

    using Signature = std::bitset<MAX_COMPONENTS>;
    using EntityID  = uint32_t;

    template<typename... Ts>
    struct TypeList {};

    template<typename T, typename List>
    struct Prepend;

    template<typename T, typename... Ts>
    struct Prepend<T, TypeList<Ts...>>
    {
        using type = TypeList<T, Ts...>;
    };

    template<typename T, typename List>
    struct RemoveFirst;

    template<typename T>
    struct RemoveFirst<T, TypeList<>>
    {
        using type = TypeList<>;
    };

    template<typename T, typename... Ts>
    struct RemoveFirst<T, TypeList<T, Ts...>>
    {
        using type = TypeList<Ts...>;
    };

    template<typename T, typename U, typename... Ts>
    struct RemoveFirst<T, TypeList<U, Ts...>>
    {
        using type = typename Prepend<U,
            typename RemoveFirst<T, TypeList<Ts...>>::type
        >::type;
    };

    template<typename List>
    struct MinType;

    template<typename T>
    struct MinType<TypeList<T>>
    {
        using type = T;
    };

    template<typename T, typename U, typename... Ts>
    struct MinType<TypeList<T, U, Ts...>>
    {
        using type = std::conditional_t<
            (get_ComponentTypeID<T>() < get_ComponentTypeID<U>()),
            typename MinType<TypeList<T, Ts...>>::type,
            typename MinType<TypeList<U, Ts...>>::type
        >;
    };

    template<typename List>
    struct SortTypeList;

    template<>
    struct SortTypeList<TypeList<>>
    {
        using type = TypeList<>;
    };

    template<typename... Ts>
    struct SortTypeList<TypeList<Ts...>>
    {
    private:
        using List = TypeList<Ts...>;
        using Min  = typename MinType<List>::type;
        using Rest = typename RemoveFirst<Min, List>::type;
    public:
        using type = typename Prepend<Min,
            typename SortTypeList<Rest>::type
        >::type;
    };

    template<typename List>
    struct ListToArchetype;

    template<typename... Ts>
    struct ListToArchetype<TypeList<Ts...>>
    {
        template<template<typename...> class Tpl>
        using apply = Tpl<Ts...>;
    };

    struct IArchetype
    {
        virtual ~IArchetype() = default;
    };

    template<typename... Components>
    struct Archetype : IArchetype
    {
        std::vector<EntityID> entities;
        std::tuple<std::vector<Components>...> component_arrays;
        emhash8::HashMap<size_t, std::unique_ptr<std::vector<size_t>>> entity_map;

        void add(EntityID entity, Components... components)
        {
            size_t page_number = entity / PAGE_SIZE;
            size_t page_offset = entity % PAGE_SIZE;

            if (!entity_map[page_number])
                entity_map[page_number] = std::make_unique<std::vector<size_t>>(PAGE_SIZE, SIZE_MAX);

            size_t index = entities.size();
            entities.push_back(entity);

            (*entity_map[page_number])[page_offset] = index;

            (std::get<std::vector<Components>>(component_arrays).push_back(components), ...);
        }

        void remove(EntityID entity)
        {
            size_t page_number = entity / PAGE_SIZE;
            size_t page_offset = entity % PAGE_SIZE;

            auto found = entity_map.find(page_number);
            assert(found != entity_map.end() && found->second);

            auto& page = *found->second;
            size_t index = page[page_offset];
            assert(index != SIZE_MAX);

            EntityID last = entities.back();
            entities[index] = last;
            entities.pop_back();

            size_t last_page_number = last / PAGE_SIZE;
            size_t last_page_offset = last % PAGE_SIZE;

            auto last_found = entity_map.find(last_page_number);
            assert(last_found != entity_map.end() && last_found->second);

            auto& last_page = *last_found->second;
            last_page[last_page_offset] = index;
            page[page_offset] = SIZE_MAX;

            ([&]
            {
                auto& array = std::get<std::vector<Components>>(component_arrays);
                array[index] = std::move(array.back());
                array.pop_back();
            }(), ...);
        }
    };

    class Manager
    {
    public:

        template<typename... Components>
        auto& getArchetype()
        {
            Signature signature;
            (signature.set(get_ComponentTypeID<Components>()), ...);

            using RawList    = TypeList<Components...>;
            using SortedList = typename SortTypeList<RawList>::type;
            using SortedArch = typename ListToArchetype<SortedList>::template apply<Archetype>;

            auto found = archetypes.find(signature);
            if (found == archetypes.end())
            {
                auto arch = std::make_unique<SortedArch>();
                auto* ptr = arch.get();
                archetypes[signature] = std::move(arch);
                return *ptr;
            }

            return *static_cast<SortedArch*>(archetypes[signature].get());
        }

        template<typename... Components>
        EntityID createEntity(Components... components)
        {
            EntityID entity = current_entityId;

            auto& archetype = getArchetype<Components...>();
            archetype.add(entity, components...);

            current_entityId++;
            return entity;
        }

        template<typename... Components, typename Function>
        void each(Function function)
        {
            auto& archetype = getArchetype<Components...>();

            for (size_t i = 0; i < archetype.entities.size(); i++)
            {
                function(
                    archetype.entities[i],
                    std::get<std::vector<Components>>(archetype.component_arrays)[i]...
                );
            }
        }

    private:

        EntityID current_entityId = 0;
        emhash8::HashMap<Signature, std::unique_ptr<IArchetype>> archetypes;
    };
}

#endif
#endif