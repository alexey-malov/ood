#pragma once

#include "ecs.hpp"
#include "libtanks/components.hpp"
#include "libtanks/player_input.hpp"

namespace libtanks::game::systems
{

// Применяет намерения управляемых сущностей к Orientation и Motion.
// Управляемая сущность — та, у которой есть PlayerInput; без Motion она
// игнорируется, поэтому после RemoveComponent<Motion> танк перестаёт управляться.
void UpdatePlayerControl(ecs::Registry& registry);

// Двигает все сущности, у которых есть Position, Orientation и Motion.
// Учитывает BoxCollider: сущность с коллайдером не входит в стену.
// Снаряды не блокируются стенами: их столкновения обрабатывает
// UpdateProjectileCollisions.
void UpdateMovement(ecs::Registry& registry, float deltaSeconds);

// Уничтожает снаряды, пересекающиеся с танком или стеной. Цели остаются живы.
void UpdateProjectileCollisions(ecs::Registry& registry);

// Уменьшает Lifetime и удаляет истёкшие сущности после обхода реестра.
void UpdateLifetime(ecs::Registry& registry, float deltaSeconds);

} // namespace libtanks::game::systems
