#include <catch2/catch_test_macros.hpp>

#include "ecs.hpp"

#include <libtanks/components.hpp>
#include <libtanks/game_constants.hpp>
#include <libtanks/geometry.hpp>
#include <libtanks/player_input.hpp>
#include <libtanks/systems.hpp>

namespace
{
constexpr auto kTag = "[libtanks]";

using ecs::Registry;
using namespace libtanks::game;
} // namespace

// ------------------------------------------------------------------
// Movement
// ------------------------------------------------------------------

TEST_CASE("MovementSystem: entity with Position, Orientation and Motion moves", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Position{ 10.0f, 20.0f });
	registry.AddComponent(entity, Orientation{ Direction::Right });
	registry.AddComponent(entity, Motion{ 5.0f });

	systems::UpdateMovement(registry, 2.0f);

	const auto& position = registry.GetComponent<Position>(entity);
	CHECK(position.x == 20.0f);
	CHECK(position.y == 20.0f);
}

TEST_CASE("MovementSystem: entity without Motion stays put", kTag)
{
	Registry registry;

	SECTION("Motion storage does not exist at all")
	{
		const auto entity = registry.CreateEntity();
		registry.AddComponent(entity, Position{ 3.0f, 4.0f });
		registry.AddComponent(entity, Orientation{ Direction::Right });

		systems::UpdateMovement(registry, 1.0f);

		const auto& position = registry.GetComponent<Position>(entity);
		CHECK(position.x == 3.0f);
		CHECK(position.y == 4.0f);
	}

	SECTION("Motion storage exists for another entity")
	{
		const auto moving = registry.CreateEntity();
		registry.AddComponent(moving, Position{ 0.0f, 0.0f });
		registry.AddComponent(moving, Orientation{ Direction::Right });
		registry.AddComponent(moving, Motion{ 10.0f });

		const auto still = registry.CreateEntity();
		registry.AddComponent(still, Position{ 3.0f, 4.0f });
		registry.AddComponent(still, Orientation{ Direction::Right });

		systems::UpdateMovement(registry, 1.0f);

		CHECK(registry.GetComponent<Position>(moving).x == 10.0f);

		const auto& position = registry.GetComponent<Position>(still);
		CHECK(position.x == 3.0f);
		CHECK(position.y == 4.0f);
	}
}

TEST_CASE("MovementSystem: entity without Orientation stays put", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Position{ 3.0f, 4.0f });
	registry.AddComponent(entity, Motion{ 10.0f });

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(entity);
	CHECK(position.x == 3.0f);
	CHECK(position.y == 4.0f);
}

TEST_CASE("MovementSystem: type markers do not affect movement", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Down });
	registry.AddComponent(tank, Motion{ 10.0f });
	registry.AddComponent(tank, Tank{});

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(tank);
	CHECK(position.x == 0.0f);
	CHECK(position.y == 10.0f);
}

TEST_CASE("MovementSystem: zero speed does not move the entity", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Position{ 5.0f, 6.0f });
	registry.AddComponent(entity, Orientation{ Direction::Left });
	registry.AddComponent(entity, Motion{ 0.0f });

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(entity);
	CHECK(position.x == 5.0f);
	CHECK(position.y == 6.0f);
}

TEST_CASE("MovementSystem: removing Motion stops the entity and keeps Orientation", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Position{ 5.0f, 6.0f });
	registry.AddComponent(entity, Orientation{ Direction::Down });
	registry.AddComponent(entity, Motion{ 10.0f });

	registry.RemoveComponent<Motion>(entity);
	REQUIRE_FALSE(registry.HasComponent<Motion>(entity));

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(entity);
	CHECK(position.x == 5.0f);
	CHECK(position.y == 6.0f);
	CHECK(registry.GetComponent<Orientation>(entity).direction == Direction::Down);
}

// ------------------------------------------------------------------
// Movement collisions
// ------------------------------------------------------------------

TEST_CASE("MovementSystem: BoxCollider blocks movement into a wall", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Right });
	registry.AddComponent(tank, Motion{ 100.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(tank);
	CHECK(position.x == 0.0f);
	CHECK(position.y == 0.0f);
}

TEST_CASE("MovementSystem: touching a wall edge is allowed", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Right });
	registry.AddComponent(tank, Motion{ 60.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	// Центры на расстоянии 40: половины размеров 20 + 20, касание разрешено.
	CHECK(registry.GetComponent<Position>(tank).x == 60.0f);
}

TEST_CASE("MovementSystem: entity without BoxCollider passes through a wall", kTag)
{
	Registry registry;
	const auto mover = registry.CreateEntity();
	registry.AddComponent(mover, Position{ 0.0f, 0.0f });
	registry.AddComponent(mover, Orientation{ Direction::Right });
	registry.AddComponent(mover, Motion{ 100.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	CHECK(registry.GetComponent<Position>(mover).x == 100.0f);
}

TEST_CASE("MovementSystem: wall without BoxCollider does not block", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Right });
	registry.AddComponent(tank, Motion{ 100.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	CHECK(registry.GetComponent<Position>(tank).x == 100.0f);
}

TEST_CASE("MovementSystem: wall blocks only within its height", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 50.0f });
	registry.AddComponent(tank, Orientation{ Direction::Right });
	registry.AddComponent(tank, Motion{ 100.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(tank);
	CHECK(position.x == 100.0f);
	CHECK(position.y == 50.0f);
}

TEST_CASE("MovementSystem: blocked entity can move along the wall", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Right });
	registry.AddComponent(tank, Motion{ 100.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);
	REQUIRE(registry.GetComponent<Position>(tank).x == 0.0f);

	registry.GetComponent<Orientation>(tank).direction = Direction::Down;
	registry.GetComponent<Motion>(tank).speed = 50.0f;
	systems::UpdateMovement(registry, 1.0f);

	const auto& position = registry.GetComponent<Position>(tank);
	CHECK(position.x == 0.0f);
	CHECK(position.y == 50.0f);
}

TEST_CASE("MovementSystem: blocked entity can move away from the wall", kTag)
{
	Registry registry;
	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 60.0f, 0.0f });
	registry.AddComponent(tank, Orientation{ Direction::Left });
	registry.AddComponent(tank, Motion{ 10.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	CHECK(registry.GetComponent<Position>(tank).x == 50.0f);
}

TEST_CASE("MovementSystem: projectile with BoxCollider is not blocked by a wall", kTag)
{
	Registry registry;
	const auto projectile = registry.CreateEntity();
	registry.AddComponent(projectile, Position{ 0.0f, 0.0f });
	registry.AddComponent(projectile, Orientation{ Direction::Right });
	registry.AddComponent(projectile, Motion{ 100.0f });
	registry.AddComponent(projectile, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(projectile, Projectile{});

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 100.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateMovement(registry, 1.0f);

	// Снаряд проходит в стену: столкновение обрабатывает UpdateProjectileCollisions.
	CHECK(registry.GetComponent<Position>(projectile).x == 100.0f);
}

// ------------------------------------------------------------------
// Projectile collisions
// ------------------------------------------------------------------

TEST_CASE("ProjectileCollisionSystem: projectile hitting a wall is destroyed", kTag)
{
	Registry registry;
	const auto projectile = registry.CreateEntity();
	registry.AddComponent(projectile, Position{ 0.0f, 0.0f });
	registry.AddComponent(projectile, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(projectile, Projectile{});

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 0.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	systems::UpdateProjectileCollisions(registry);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(projectile));
	CHECK(registry.IsEntityAliveUnchecked(wall));
}

TEST_CASE("ProjectileCollisionSystem: projectile hitting a tank is destroyed", kTag)
{
	Registry registry;
	const auto projectile = registry.CreateEntity();
	registry.AddComponent(projectile, Position{ 0.0f, 0.0f });
	registry.AddComponent(projectile, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(projectile, Projectile{});

	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 0.0f, 0.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(tank, Tank{});

	systems::UpdateProjectileCollisions(registry);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(projectile));
	CHECK(registry.IsEntityAliveUnchecked(tank));
}

TEST_CASE("ProjectileCollisionSystem: projectile without a hit survives", kTag)
{
	Registry registry;
	const auto projectile = registry.CreateEntity();
	registry.AddComponent(projectile, Position{ 0.0f, 0.0f });
	registry.AddComponent(projectile, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(projectile, Projectile{});

	const auto tank = registry.CreateEntity();
	registry.AddComponent(tank, Position{ 100.0f, 0.0f });
	registry.AddComponent(tank, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(tank, Tank{});

	systems::UpdateProjectileCollisions(registry);

	CHECK(registry.IsEntityAliveUnchecked(projectile));
	CHECK(registry.IsEntityAliveUnchecked(tank));
}

TEST_CASE("ProjectileCollisionSystem: other projectiles are not targets", kTag)
{
	Registry registry;

	const auto first = registry.CreateEntity();
	registry.AddComponent(first, Position{ 0.0f, 0.0f });
	registry.AddComponent(first, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(first, Projectile{});

	const auto second = registry.CreateEntity();
	registry.AddComponent(second, Position{ 0.0f, 0.0f });
	registry.AddComponent(second, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(second, Projectile{});

	systems::UpdateProjectileCollisions(registry);

	CHECK(registry.IsEntityAliveUnchecked(first));
	CHECK(registry.IsEntityAliveUnchecked(second));
}

TEST_CASE("ProjectileCollisionSystem: several hit projectiles are destroyed in one pass", kTag)
{
	Registry registry;

	const auto wall = registry.CreateEntity();
	registry.AddComponent(wall, Position{ 0.0f, 0.0f });
	registry.AddComponent(wall, BoxCollider{ 40.0f, 40.0f });
	registry.AddComponent(wall, Wall{});

	const auto first = registry.CreateEntity();
	registry.AddComponent(first, Position{ 0.0f, 0.0f });
	registry.AddComponent(first, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(first, Projectile{});

	const auto second = registry.CreateEntity();
	registry.AddComponent(second, Position{ 0.0f, 0.0f });
	registry.AddComponent(second, BoxCollider{ 10.0f, 10.0f });
	registry.AddComponent(second, Projectile{});

	systems::UpdateProjectileCollisions(registry);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(first));
	CHECK_FALSE(registry.IsEntityAliveUnchecked(second));
	CHECK(registry.IsEntityAliveUnchecked(wall));
}

// ------------------------------------------------------------------
// Lifetime
// ------------------------------------------------------------------

TEST_CASE("LifetimeSystem: expired entity is destroyed", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Lifetime{ 0.5f });

	systems::UpdateLifetime(registry, 0.6f);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(entity));
	CHECK_FALSE(registry.HasComponent<Lifetime>(entity));
}

TEST_CASE("LifetimeSystem: entity expires exactly at zero", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Lifetime{ 0.5f });

	systems::UpdateLifetime(registry, 0.5f);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(entity));
}

TEST_CASE("LifetimeSystem: remaining time is decremented while alive", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Lifetime{ 1.0f });

	systems::UpdateLifetime(registry, 0.25f);

	CHECK(registry.IsEntityAliveUnchecked(entity));
	CHECK(registry.GetComponent<Lifetime>(entity).secondsRemaining == 0.75f);
}

TEST_CASE("LifetimeSystem: several entities expire in one pass, others survive", kTag)
{
	Registry registry;

	const auto first = registry.CreateEntity();
	registry.AddComponent(first, Lifetime{ 0.1f });

	const auto second = registry.CreateEntity();
	registry.AddComponent(second, Lifetime{ 0.2f });

	const auto survivor = registry.CreateEntity();
	registry.AddComponent(survivor, Position{ 7.0f, 8.0f });

	systems::UpdateLifetime(registry, 0.3f);

	CHECK_FALSE(registry.IsEntityAliveUnchecked(first));
	CHECK_FALSE(registry.IsEntityAliveUnchecked(second));

	CHECK(registry.IsEntityAliveUnchecked(survivor));
	CHECK(registry.GetComponent<Position>(survivor).x == 7.0f);
}

// ------------------------------------------------------------------
// Player control
// ------------------------------------------------------------------

TEST_CASE("PlayerControlSystem: movement intent sets orientation and speed", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, PlayerInput{ .movement = Direction::Left });
	registry.AddComponent(entity, Orientation{ Direction::Up });
	registry.AddComponent(entity, Motion{ 0.0f });

	systems::UpdatePlayerControl(registry);

	const auto& orientation = registry.GetComponent<Orientation>(entity);
	const auto& motion = registry.GetComponent<Motion>(entity);
	CHECK(orientation.direction == Direction::Left);
	CHECK(motion.speed == kTankSpeed);
}

TEST_CASE("PlayerControlSystem: empty input stops the entity and keeps orientation", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, PlayerInput{});
	registry.AddComponent(entity, Orientation{ Direction::Down });
	registry.AddComponent(entity, Motion{ kTankSpeed });

	systems::UpdatePlayerControl(registry);

	const auto& orientation = registry.GetComponent<Orientation>(entity);
	const auto& motion = registry.GetComponent<Motion>(entity);
	CHECK(orientation.direction == Direction::Down);
	CHECK(motion.speed == 0.0f);
}

TEST_CASE("PlayerControlSystem: entity without Motion is ignored", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, PlayerInput{ .movement = Direction::Up });
	registry.AddComponent(entity, Orientation{ Direction::Left });

	CHECK_NOTHROW(systems::UpdatePlayerControl(registry));
	CHECK(registry.GetComponent<Orientation>(entity).direction == Direction::Left);
}

TEST_CASE("PlayerControlSystem: entity without PlayerInput is not controlled", kTag)
{
	Registry registry;
	const auto entity = registry.CreateEntity();
	registry.AddComponent(entity, Orientation{ Direction::Left });
	registry.AddComponent(entity, Motion{ kTankSpeed });

	systems::UpdatePlayerControl(registry);

	CHECK(registry.GetComponent<Orientation>(entity).direction == Direction::Left);
	CHECK(registry.GetComponent<Motion>(entity).speed == kTankSpeed);
}
