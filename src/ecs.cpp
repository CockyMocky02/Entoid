#include "ecs.hpp"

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
    for (auto &sys : this->systems)
    {
        sys->update(*this, dt);
    }
}
