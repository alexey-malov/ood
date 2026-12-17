#include <catch2/catch_test_macros.hpp>

#include <libtanks/collision.hpp>
#include <libtanks/components.hpp>
#include <libtanks/game.hpp>
#include <libtanks/game_constants.hpp>
#include <libtanks/geometry.hpp>
#include <libtanks/player_input.hpp>

#include <type_traits>

TEST_CASE("libtanks: public headers are includable by consumers", "[libtanks]")
{
	const libtanks::game::Position position{ 1.0f, 2.0f };
	CHECK(position.x == 1.0f);
	CHECK(position.y == 2.0f);

	const libtanks::game::Orientation orientation{ libtanks::game::Direction::Down };
	CHECK(orientation.direction == libtanks::game::Direction::Down);

	const libtanks::game::Motion motion{ 10.0f };
	CHECK(motion.speed == 10.0f);

	const libtanks::game::BoxCollider collider{ 40.0f, 30.0f };
	CHECK(collider.width == 40.0f);
	CHECK(collider.height == 30.0f);
}

TEST_CASE("World: creates tank with simulation components", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 10.0f, 20.0f });

	const auto& registry = world.GetRegistry();
	const auto& position = registry.GetComponent<Position>(tank);
	CHECK(position.x == 10.0f);
	CHECK(position.y == 20.0f);

	const auto& collider = registry.GetComponent<BoxCollider>(tank);
	CHECK(collider.width == kTankSize);
	CHECK(collider.height == kTankSize);

	CHECK(registry.GetComponent<Orientation>(tank).direction == Direction::Up);
	CHECK(registry.GetComponent<Motion>(tank).speed == 0.0f);
	CHECK(registry.HasComponent<Tank>(tank));
	CHECK_FALSE(registry.HasComponent<PlayerInput>(tank));
}

TEST_CASE("World: tank does not move without input", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 50.0f, 60.0f });

	world.Update(1.0f);

	const auto& position = world.GetRegistry().GetComponent<Position>(tank);
	CHECK(position.x == 50.0f);
	CHECK(position.y == 60.0f);
}

TEST_CASE("World: tank moves while movement input is held", "[libtanks]")
{
	using namespace libtanks::game;

	constexpr float kHalfSecond = 0.5f;
	constexpr float kDistance = kTankSpeed * kHalfSecond;

	const auto movesTo = [](Direction direction, Position expected) {
		World world;
		const auto tank = world.CreateTank({ 100.0f, 100.0f });

		world.SetPlayerInput(tank, PlayerInput{ .movement = direction });
		world.Update(kHalfSecond);

		const auto& position = world.GetRegistry().GetComponent<Position>(tank);
		CHECK(position.x == expected.x);
		CHECK(position.y == expected.y);
	};

	movesTo(Direction::Up, { 100.0f, 100.0f - kDistance });
	movesTo(Direction::Down, { 100.0f, 100.0f + kDistance });
	movesTo(Direction::Left, { 100.0f - kDistance, 100.0f });
	movesTo(Direction::Right, { 100.0f + kDistance, 100.0f });
}

TEST_CASE("World: releasing movement stops the tank", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });

	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Right });
	world.Update(0.5f);
	const auto movedX = world.GetRegistry().GetComponent<Position>(tank).x;
	REQUIRE(movedX == 100.0f + kTankSpeed * 0.5f);

	world.SetPlayerInput(tank, PlayerInput{});
	world.Update(0.5f);

	CHECK(world.GetRegistry().GetComponent<Position>(tank).x == movedX);
}

TEST_CASE("World: movement keeps orientation and speed", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });

	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Down });
	world.Update(1.0f);

	const auto& registry = world.GetRegistry();
	CHECK(registry.GetComponent<Orientation>(tank).direction == Direction::Down);
	CHECK(registry.GetComponent<Motion>(tank).speed == kTankSpeed);
}

TEST_CASE("World: input moves only the targeted tank", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto first = world.CreateTank({ 100.0f, 300.0f });
	const auto second = world.CreateTank({ 500.0f, 300.0f });

	world.SetPlayerInput(first, PlayerInput{ .movement = Direction::Right });
	world.Update(0.5f);

	const auto& registry = world.GetRegistry();
	CHECK(registry.GetComponent<Position>(first).x == 100.0f + kTankSpeed * 0.5f);
	CHECK(registry.GetComponent<Position>(second).x == 500.0f);
	CHECK(registry.GetComponent<Position>(second).y == 300.0f);
}

TEST_CASE("World: DirectionVector maps directions to screen coordinates", "[libtanks]")
{
	using namespace libtanks::game;

	static_assert(std::is_same_v<decltype(DirectionVector(Direction::Up)), Vector2>);

	const auto up = DirectionVector(Direction::Up);
	CHECK(up.x == 0.0f);
	CHECK(up.y == -1.0f);

	const auto right = DirectionVector(Direction::Right);
	CHECK(right.x == 1.0f);
	CHECK(right.y == 0.0f);
}

TEST_CASE("World: tank and projectile have their markers", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	const auto projectile = world.SpawnProjectile(tank);

	const auto& registry = world.GetRegistry();
	CHECK(registry.HasComponent<Tank>(tank));
	CHECK_FALSE(registry.HasComponent<Projectile>(tank));

	CHECK(registry.HasComponent<Projectile>(projectile));
	CHECK_FALSE(registry.HasComponent<Tank>(projectile));
}

TEST_CASE("World: projectile has a collider", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	const auto projectile = world.SpawnProjectile(tank);

	const auto& collider = world.GetRegistry().GetComponent<BoxCollider>(projectile);
	CHECK(collider.width == kProjectileSize);
	CHECK(collider.height == kProjectileSize);
}

TEST_CASE("World: projectile spawns at the muzzle in the tank direction", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Right });
	world.Update(0.0f);

	const auto projectile = world.SpawnProjectile(tank);

	const auto& registry = world.GetRegistry();
	const auto& position = registry.GetComponent<Position>(projectile);
	CHECK(position.x == 100.0f + kMuzzleDistance);
	CHECK(position.y == 100.0f);

	CHECK(registry.GetComponent<Orientation>(projectile).direction == Direction::Right);
	CHECK(registry.GetComponent<Motion>(projectile).speed == kProjectileSpeed);

	CHECK(registry.HasComponent<Lifetime>(projectile));
}

TEST_CASE("World: shoot input fires in the direction chosen in the same frame", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });

	// Направление и выстрел приходят одним кадром: снаряд обязан полететь вправо,
	// а не в стартовом направлении Up.
	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Right, .shoot = true });
	world.Update(0.0f);

	Position projectilePosition{};
	auto projectiles = 0;
	world.GetRegistry().Each<Projectile, Position>(
		[&projectiles, &projectilePosition](ecs::Entity, const Projectile&, const Position& position) {
			++projectiles;
			projectilePosition = position;
		});

	REQUIRE(projectiles == 1);
	CHECK(projectilePosition.x == 100.0f + kMuzzleDistance);
	CHECK(projectilePosition.y == 100.0f);

	// shoot — команда на один кадр: без нового нажатия второго снаряда нет.
	CHECK_FALSE(world.GetRegistry().GetComponent<PlayerInput>(tank).shoot);

	world.Update(0.0f);

	auto projectilesAfterNextFrame = 0;
	world.GetRegistry().Each<Projectile>(
		[&projectilesAfterNextFrame](ecs::Entity, const Projectile&) { ++projectilesAfterNextFrame; });
	CHECK(projectilesAfterNextFrame == 1);
}

TEST_CASE("World: projectile flies with its own speed", "[libtanks]")
{
	using namespace libtanks::game;

	constexpr float kHalfSecond = 0.5f;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Right });
	world.Update(0.0f);

	const auto projectile = world.SpawnProjectile(tank);

	world.SetPlayerInput(tank, PlayerInput{});
	world.Update(kHalfSecond);

	// Танк стоит, снаряд летит со своей скоростью.
	CHECK(world.GetRegistry().GetComponent<Position>(tank).x == 100.0f);
	CHECK(world.GetRegistry().GetComponent<Position>(projectile).x == 100.0f + kMuzzleDistance + kProjectileSpeed * kHalfSecond);
	CHECK(world.GetRegistry().GetComponent<Position>(projectile).y == 100.0f);
}

TEST_CASE("World: projectile disappears when its lifetime ends", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	const auto projectile = world.SpawnProjectile(tank);

	CHECK(world.GetRegistry().HasComponent<Position>(projectile));
	CHECK_FALSE(world.GetRegistry().HasComponent<Lifetime>(tank));

	world.Update(kProjectileLifetime + 0.1f);

	CHECK_FALSE(world.GetRegistry().HasComponent<Position>(projectile));
	CHECK(world.GetRegistry().HasComponent<Position>(tank));
}

TEST_CASE("World: creates wall with position, marker and collider", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto wall = world.CreateWall({ 30.0f, 40.0f });

	const auto& registry = world.GetRegistry();
	const auto& position = registry.GetComponent<Position>(wall);
	CHECK(position.x == 30.0f);
	CHECK(position.y == 40.0f);

	const auto& collider = registry.GetComponent<BoxCollider>(wall);
	CHECK(collider.width == kWallSize);
	CHECK(collider.height == kWallSize);

	CHECK(registry.HasComponent<Wall>(wall));
	CHECK_FALSE(registry.HasComponent<Tank>(wall));
	CHECK_FALSE(registry.HasComponent<Projectile>(wall));
	CHECK_FALSE(registry.HasComponent<Orientation>(wall));
	CHECK_FALSE(registry.HasComponent<Motion>(wall));
	CHECK_FALSE(registry.HasComponent<Lifetime>(wall));

	// Тот же запрос, что использует рендер: стена должна находиться ровно одна.
	auto walls = 0;
	registry.Each<Wall, Position>([&walls](ecs::Entity, const Wall&, const Position&) { ++walls; });
	CHECK(walls == 1);
}

TEST_CASE("World: wall stays in place and survives updates", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto wall = world.CreateWall({ 30.0f, 40.0f });

	world.Update(kProjectileLifetime + 1.0f);

	const auto& registry = world.GetRegistry();
	const auto& position = registry.GetComponent<Position>(wall);
	CHECK(position.x == 30.0f);
	CHECK(position.y == 40.0f);
	CHECK(registry.HasComponent<Wall>(wall));
}

TEST_CASE("World: tank stops at wall", "[libtanks]")
{
	using namespace libtanks::game;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	const auto wall = world.CreateWall({ 300.0f, 100.0f });

	world.SetPlayerInput(tank, PlayerInput{ .movement = Direction::Right });
	for (auto frame = 0; frame < 60; ++frame)
	{
		world.Update(1.0f / 60.0f);
	}

	const auto& registry = world.GetRegistry();
	const auto& tankPosition = registry.GetComponent<Position>(tank);
	const auto& wallPosition = registry.GetComponent<Position>(wall);
	const auto& tankCollider = registry.GetComponent<BoxCollider>(tank);
	const auto& wallCollider = registry.GetComponent<BoxCollider>(wall);

	CHECK(tankPosition.y == 100.0f);
	CHECK(tankPosition.x > 100.0f);
	CHECK(tankPosition.x < wallPosition.x);
	CHECK_FALSE(Overlaps(tankPosition, tankCollider, wallPosition, wallCollider));
}

TEST_CASE("World: projectile is destroyed when it hits a wall", "[libtanks]")
{
	using namespace libtanks::game;

	constexpr auto kFrameSeconds = 1.0f / 60.0f;
	constexpr auto kMaxFrames = 30;

	World world;
	const auto tank = world.CreateTank({ 100.0f, 100.0f });
	const auto wall = world.CreateWall({ 100.0f, 0.0f });

	// Танк по умолчанию смотрит вверх: снаряд летит от танка к стене.
	const auto projectile = world.SpawnProjectile(tank);

	for (auto frame = 0; frame < kMaxFrames && world.GetRegistry().HasComponent<Position>(projectile); ++frame)
	{
		world.Update(kFrameSeconds);
	}

	const auto& registry = world.GetRegistry();
	CHECK_FALSE(registry.HasComponent<Position>(projectile));
	CHECK(registry.HasComponent<Position>(wall));
	CHECK(registry.HasComponent<Position>(tank));
}

TEST_CASE("World: projectile is destroyed when it hits a tank", "[libtanks]")
{
	using namespace libtanks::game;

	constexpr auto kFrameSeconds = 1.0f / 60.0f;
	constexpr auto kMaxFrames = 30;

	World world;
	const auto shooter = world.CreateTank({ 100.0f, 100.0f });
	const auto target = world.CreateTank({ 100.0f, 0.0f });

	const auto projectile = world.SpawnProjectile(shooter);

	for (auto frame = 0; frame < kMaxFrames && world.GetRegistry().HasComponent<Position>(projectile); ++frame)
	{
		world.Update(kFrameSeconds);
	}

	const auto& registry = world.GetRegistry();
	CHECK_FALSE(registry.HasComponent<Position>(projectile));
	CHECK(registry.HasComponent<Position>(shooter));
	CHECK(registry.HasComponent<Position>(target));
}
