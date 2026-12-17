#include "libtanks/game.hpp"

#include "libtanks/game_constants.hpp"
#include "libtanks/systems.hpp"

#include <cassert>
#include <vector>

namespace libtanks::game
{

ecs::Entity World::CreateTank(Position position)
{
	// Выделяем сущность для танка и сразу добавляем компоненты
	const auto tank = m_registry.CreateEntity();
	// Задаём начальное положение, коллайдер, направление и скорость танка.
	m_registry.AddComponent(tank, position);
	m_registry.AddComponent(tank, BoxCollider{ kTankSize, kTankSize });
	m_registry.AddComponent(tank, Orientation{ Direction::Up });
	m_registry.AddComponent(tank, Motion{ 0.0f });
	// Маркер, позволяющий отличать танки от снарядов и других сущностей.
	m_registry.AddComponent(tank, Tank{});
	return tank;
}

ecs::Entity World::CreateWall(Position position)
{
	const auto wall = m_registry.CreateEntity();
	m_registry.AddComponent(wall, position);
	m_registry.AddComponent(wall, BoxCollider{ kWallSize, kWallSize });
	// Маркер, позволяющий отличать стены от танков и снарядов.
	m_registry.AddComponent(wall, Wall{});
	return wall;
}

void World::SetPlayerInput(ecs::Entity entity, const PlayerInput& input)
{
	assert(m_registry.IsEntityAliveUnchecked(entity) && "Entity is not alive");

	// Добавляем PlayerInput, если его нет, поэтому вызывать нужно вне Update и вне Each.
	if (auto* inputComponent = m_registry.FindComponent<PlayerInput>(entity))
	{
		*inputComponent = input;
		return;
	}

	m_registry.AddComponent(entity, input);
}

ecs::Entity World::SpawnProjectile(ecs::Entity tank)
{
	// Копии, а не ссылки: добавление компонента снаряду может перераспределить
	// векторы хранилищ Position и Orientation.
	const auto tankPosition = m_registry.GetComponent<Position>(tank);
	const auto tankOrientation = m_registry.GetComponent<Orientation>(tank);
	const auto direction = DirectionVector(tankOrientation.direction);

	// Создаём снаряд на срезе ствола танка, летящий в его текущем направлении.
	const auto projectile = m_registry.CreateEntity();
	m_registry.AddComponent(
		projectile,
		Position{
			tankPosition.x + direction.x * kMuzzleDistance,
			tankPosition.y + direction.y * kMuzzleDistance,
		});
	m_registry.AddComponent(projectile, BoxCollider{ kProjectileSize, kProjectileSize });
	m_registry.AddComponent(projectile, tankOrientation);
	m_registry.AddComponent(projectile, Motion{ kProjectileSpeed });
	m_registry.AddComponent(projectile, Lifetime{ kProjectileLifetime });

	// Маркер, позволяющий отличать снаряды от танков и других сущностей.
	m_registry.AddComponent(projectile, Projectile{});
	return projectile;
}

void World::Update(float deltaSeconds)
{
	systems::UpdatePlayerControl(m_registry);

	// Спавн между контролем и движением: снаряд летит в только что выбранном
	// направлении и успевает сдвинуться в этом же кадре.
	SpawnShots();

	systems::UpdateMovement(m_registry, deltaSeconds);
	systems::UpdateProjectileCollisions(m_registry);
	systems::UpdateLifetime(m_registry, deltaSeconds);
}

const ecs::Registry& World::GetRegistry() const noexcept
{
	return m_registry;
}

void World::SpawnShots()
{
	std::vector<ecs::Entity> shooters;

	// shoot — команда на один кадр: гасим флаг при использовании.
	m_registry.Each<PlayerInput>([&shooters](ecs::Entity entity, PlayerInput& input) {
		if (!input.shoot)
		{
			return;
		}

		input.shoot = false;
		shooters.push_back(entity);
	});

	// Спавн после обхода: добавление компонентов меняет структуру реестра.
	for (const auto entity : shooters)
	{
		if (m_registry.HasComponent<Position>(entity) && m_registry.HasComponent<Orientation>(entity))
		{
			SpawnProjectile(entity);
		}
	}
}

} // namespace libtanks::game
