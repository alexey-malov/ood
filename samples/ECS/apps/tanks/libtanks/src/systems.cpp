#include "libtanks/systems.hpp"

#include "libtanks/collision.hpp"
#include "libtanks/game_constants.hpp"

#include <vector>

namespace libtanks::game::systems
{

namespace
{
struct ColliderBox
{
	Position position;
	BoxCollider collider;
};

bool OverlapsAny(const std::vector<ColliderBox>& obstacles, const Position& position, const BoxCollider& collider)
{
	for (const auto& obstacle : obstacles)
	{
		if (Overlaps(position, collider, obstacle.position, obstacle.collider))
		{
			return true;
		}
	}

	return false;
}
} // namespace

void UpdatePlayerControl(ecs::Registry& registry)
{
	registry.Each<PlayerInput, Orientation, Motion>(
		[](ecs::Entity, const PlayerInput& input, Orientation& orientation, Motion& motion) {
			if (input.movement)
			{
				orientation.direction = *input.movement;
				motion.speed = kTankSpeed;
				return;
			}

			motion.speed = 0.0f;
		});
}

void UpdateMovement(ecs::Registry& registry, float deltaSeconds)
{
	std::vector<ColliderBox> walls;

	// Стены неподвижны: собираем их до перемещения, чтобы проверять позицию-кандидат.
	registry.Each<Wall, Position, BoxCollider>(
		[&walls](ecs::Entity, const Wall&, const Position& position, const BoxCollider& collider) {
			walls.push_back({ position, collider });
		});

	registry.Each<Position, Orientation, Motion>(
		[&registry, &walls, deltaSeconds](ecs::Entity entity, Position& position, const Orientation& orientation, const Motion& motion) {
			const auto direction = DirectionVector(orientation.direction);
			const Position next{
				position.x + direction.x * motion.speed * deltaSeconds,
				position.y + direction.y * motion.speed * deltaSeconds,
			};

			// Снаряды не блокируются стенами: они должны долететь до цели, чтобы
			// UpdateProjectileCollisions обнаружила пересечение и уничтожила их.
			const auto* collider = registry.FindComponent<BoxCollider>(entity);
			if (collider != nullptr && !registry.HasComponent<Projectile>(entity) && OverlapsAny(walls, next, *collider))
			{
				return;
			}

			position = next;
		});
}

void UpdateProjectileCollisions(ecs::Registry& registry)
{
	// Цели неподвижны в пределах системы: собираем их до обхода снарядов.
	std::vector<ColliderBox> targets;

	registry.Each<Tank, Position, BoxCollider>(
		[&targets](ecs::Entity, const Tank&, const Position& position, const BoxCollider& collider) {
			targets.push_back({ position, collider });
		});

	registry.Each<Wall, Position, BoxCollider>(
		[&targets](ecs::Entity, const Wall&, const Position& position, const BoxCollider& collider) {
			targets.push_back({ position, collider });
		});

	std::vector<ecs::Entity> hitProjectiles;

	registry.Each<Projectile, Position, BoxCollider>(
		[&targets, &hitProjectiles](ecs::Entity entity, const Projectile&, const Position& position, const BoxCollider& collider) {
			if (OverlapsAny(targets, position, collider))
			{
				hitProjectiles.push_back(entity);
			}
		});

	// Удаление после обхода: внутри Each нельзя менять структуру реестра.
	for (const auto entity : hitProjectiles)
	{
		registry.DestroyEntity(entity);
	}
}

void UpdateLifetime(ecs::Registry& registry, float deltaSeconds)
{
	std::vector<ecs::Entity> expired;

	registry.Each<Lifetime>([deltaSeconds, &expired](ecs::Entity entity, Lifetime& lifetime) {
		lifetime.secondsRemaining -= deltaSeconds;
		if (lifetime.secondsRemaining <= 0.0f)
		{
			expired.push_back(entity);
		}
	});

	for (const auto entity : expired)
	{
		registry.DestroyEntity(entity);
	}
}

} // namespace libtanks::game::systems
