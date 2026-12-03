#include "ecs.hpp"

template <typename comp_class>
comp_class *Component<comp_class>::get_mut(EntityID entID)
{
    // Look it up
    auto it = this->ent_IDs.find(entID);

    // Return nullptr if nothing is found
    if (it == this->ent_IDs.end())
    {
        return nullptr;
    }

    // Return adress of the component object
    return &this->comp_vec[it->second];
}

template <typename comp_class>
const comp_class *Component<comp_class>::get(EntityID entID) const
{
    // Look it up
    auto it = this->ent_IDs.find(entID);

    // Return nullptr if nothing is found
    if (it == this->ent_IDs.end())
    {
        return nullptr;
    }

    // Return adress of the component object
    return &this->comp_vec[it->second];
}

template <typename comp_class>
void Component<comp_class>::insert(EntityID entID, comp_class &&comp_obj)
{
    if (this->ent_IDs.contains(entID))
    {
        std::cout << "[WARNING] Inserting an already existing entity was attempted, ignoring." << std::endl;
        return;
    }

    this->comp_vec.push_back(std::move(comp_obj));
    this->ent_IDs_vec.push_back(entID);
    this->ent_IDs[entID] = this->comp_vec.size() - 1;
}

template <typename comp_class>
void Component<comp_class>::remove(EntityID entID)
{
    // Look it up
    auto it = this->ent_IDs.find(entID);

    // Return and warn if it doesn't exist
    if (it == this->ent_IDs.end())
    {
        return;
    }

    auto index = it->second;
    auto last = comp_vec.size() - 1;

    // Swap if needed
    if (index != last)
    {
        this->ent_IDs.at(this->ent_IDs_vec.back()) = index;

        std::swap(this->comp_vec[last], this->comp_vec[index]);
        std::swap(this->ent_IDs_vec[last], this->ent_IDs_vec[index]);
    }

    // Clean up
    this->comp_vec.pop_back();
    this->ent_IDs_vec.pop_back();
    this->ent_IDs.erase(it);
}

template <typename comp_class>
size_t Component<comp_class>::size() const
{
    return this->ent_IDs_vec.size();
}

template <typename comp_class>
const std::vector<EntityID> &Component<comp_class>::get_Entity_IDs() const
{
    return this->ent_IDs_vec;
}

template <typename comp_class>
bool Component<comp_class>::contains(EntityID entID) const
{
    return this->ent_IDs.contains(entID);
}

template <typename... Types>
    requires(sizeof...(Types) > 0)
std::vector<EntityID> ECS::query() const
{
    // First we get the storages for the types
    std::vector<const IComponent *> storages{
        components.at(typeid(Types)).get()...};

    const IComponent *smallest = *std::min_element(
        storages.begin(),
        storages.end(),
        [](const IComponent *a, const IComponent *b)
        {
            return a->size() < b->size();
        });

    std::vector<EntityID> out_IDs;

    for (const EntityID &entID : smallest->get_Entity_IDs())
    {
        bool contains = true;
        for (const IComponent *storage : storages)
        {
            if (storage != smallest && !storage->contains(entID))
            {
                contains = false;
                break;
            }
        }
        if (contains)
        {
            out_IDs.push_back(entID);
        }
    }

    return out_IDs;
}

template <typename T>
void ECS::add_component()
{
    this->components[typeid(T)] = std::make_unique<Component<T>>();
}

template <typename T>
void ECS::remove_component(bool delete_hanging)
{
    if (delete_hanging)
    {
        std::vector<EntityID> entities_only_with_this_component;

        const std::unique_ptr<IComponent> &target_component = this->components.at(typeid(T));

        // Not fast, but it does it job, maybe...
        // Let's assume this isn't used often...
        for (const EntityID &ent : target_component->get_Entity_IDs())
        {
            bool only_this_component = true;

            // Check every other component for this entity wether it has multiple components and not just this one
            for (auto &[key, comp] : this->components)
            {
                if (key != typeid(T) && comp->contains(ent))
                {
                    only_this_component = false;
                    break;
                }
            }

            if (only_this_component)
            {
                entities_only_with_this_component.push_back(ent);
            }
        }

        for (EntityID entid : entities_only_with_this_component)
        {
            this->destroy_entity(entid);
        }
    }

    this->components.erase(typeid(T));
}

template <typename T>
    requires std::derived_from<T, ISystem>
void ECS::add_system()
{
    this->systems[typeid(T)] = std::make_unique<T>();
}

template <typename T>
void ECS::remove_system()
{
    this->systems.erase(typeid(T));
}

template <typename T>
    requires(!std::is_reference_v<T> &&
             !std::is_const_v<T>)
void ECS::link_component(EntityID id, T &&object)
{
    if (this->is_alive(id))
    {
        auto &storage = static_cast<Component<T> &>(
            *this->components.at(typeid(T)));

        storage.insert(id, std::move(object));
    }
    else
    {
        std::cout << "[WARNING] Tried to link a nonexistent entity. Discarding." << std::endl;
    }
}

template <typename... Types>
    requires((!std::is_reference_v<Types> && !std::is_const_v<Types>) && ...)
EntityID ECS::create_entity_and_link_components(Types &&...objects)
{
    EntityID id = create_entity();

    (link_component(id, std::move(objects)), ...);

    return id;
}

template <typename T>
void ECS::unlink_component(EntityID entID)
{
    auto &storage = *this->components.at(typeid(T));

    storage.remove(entID);
}

template <typename T>
bool ECS::has_component(EntityID entID) const
{
    return this->components.at(typeid(T))->contains(entID);
}

template <typename T>
T *ECS::get_mut(EntityID entID)
{
    auto &storage = static_cast<Component<T> &>(
        *this->components.at(typeid(T)));
    return storage.get_mut(entID);
}

template <typename T>
const T *ECS::get(EntityID entID) const
{
    auto &storage = static_cast<Component<T> &>(
        *this->components.at(typeid(T)));
    return storage.get(entID);
}

EntityID ECS::create_entity()
{
    this->entities.insert(this->nextfreeID);
    return this->nextfreeID++;
}

void ECS::destroy_entity(EntityID entID)
{
    for (auto &[key, comp] : this->components)
    {
        // Will throw many warnings... Maybe comment that out
        comp->remove(entID);
    }
    this->entities.erase(entID);
}

bool ECS::is_alive(EntityID entID) const
{
    return this->entities.contains(entID);
}

void ECS::update(float dt)
{
    for (auto &[key, sys] : this->systems)
    {
        sys->update(*this, dt);
    }
}
