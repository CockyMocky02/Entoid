#pragma once

#include <vector>
#include <unordered_map>
#include <utility>
#include <memory>
#include <unordered_set>
#include <typeindex>
#include <typeinfo>
#include <algorithm>
#include <iostream>
#include <concepts>
#include <type_traits>

// An entity is ONLY an ID, actually
using EntityID = unsigned int;

class IComponent
{
public:
    virtual void remove(EntityID entID) = 0;
    virtual size_t size() const = 0;
    virtual const std::vector<EntityID> &get_Entity_IDs() const = 0;
    virtual bool contains(EntityID entID) const = 0;

    virtual ~IComponent() = default;
};

// General class of a component
template <typename comp_class>
class Component : public IComponent
{
private:
    // All entity IDs that have this component
    // This maps index to entityID
    std::vector<EntityID> ent_IDs_vec;
    // This maps EntityID to index in the component vector
    std::unordered_map<EntityID, unsigned int> ent_IDs;
    // Has map is EntityID
    // Here the actual data is stored
    std::vector<comp_class> comp_vec;

public:
    comp_class *get_mut(EntityID entID);         // Mutable
    const comp_class *get(EntityID entID) const; // Read-only
    void insert(EntityID entID, comp_class &&comp_obj);
    void remove(EntityID entID) override;
    size_t size() const override;
    const std::vector<EntityID> &get_Entity_IDs() const override;
    virtual bool contains(EntityID entID) const override;
};

class ECS;

// General class of a sytem
class ISystem
{
public:
    virtual void update(ECS &ecs, float dt) = 0;

    virtual ~ISystem() = default;
};

class ECS
{
private:
    std::unordered_set<EntityID> entities;

    std::unordered_map<
        std::type_index,
        std::unique_ptr<IComponent>>
        components;

    std::unordered_map<
        std::type_index,
        std::unique_ptr<ISystem>>
        systems;

    EntityID nextfreeID = 0;

public:
    // Queries
    template <typename... Types>
        requires(sizeof...(Types) > 0)
    std::vector<EntityID> query() const;

    // Component registration
    template <typename T>
    void add_component();

    template <typename T>
    void remove_component(bool delete_hanging = false);

    // System registration
    template <typename T>
        requires std::derived_from<T, ISystem>
    void add_system();

    template <typename T>
    void remove_system();

    // Entity management
    EntityID create_entity();
    void destroy_entity(EntityID entID);
    bool is_alive(EntityID entID) const;

    // Component management
    template <typename T>
        requires(!std::is_reference_v<T> &&
                 !std::is_const_v<T>)
    void link_component(EntityID id, T &&object);

    template <typename... Types>
        requires((!std::is_reference_v<Types> &&
                  !std::is_const_v<Types>) &&
                 ...)
    EntityID create_entity_and_link_components(Types &&...objects);

    template <typename T>
    void unlink_component(EntityID entID);

    template <typename T>
    bool has_component(EntityID entID) const;

    // Component access
    template <typename T>
    T *get_mut(EntityID entID);

    template <typename T>
    const T *get(EntityID entID) const;

    // System execution
    void update(float dt);
};
