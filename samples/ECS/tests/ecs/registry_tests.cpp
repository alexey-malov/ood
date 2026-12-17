#include <catch2/catch_test_macros.hpp>

#include "ecs.hpp"

#include <type_traits>
#include <utility>

namespace
{
constexpr auto kTag = "[Registry]";

using ecs::Registry;

struct Position
{
	float x, y;
};

struct Velocity
{
	float dx, dy;
};

enum class Direction
{
	Up,
};

// Дедукция типа ограничена class/struct: литералы и перечисления не должны
// молча создавать хранилища своих типов.
template <typename T>
concept AcceptsDeducedComponent = requires(Registry& registry, ecs::Entity entity, T value) {
	registry.AddComponent(entity, value);
};

static_assert(AcceptsDeducedComponent<Position>);
static_assert(!AcceptsDeducedComponent<unsigned>);
static_assert(!AcceptsDeducedComponent<Direction>);
} // namespace

TEST_CASE("Registry: AddComponent", kTag)
{
	SECTION("returns reference with correct values")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		auto& position = registry.AddComponent<Position>(entity, 1.0f, 2.0f);
		REQUIRE(position.x == 1.0f);
		REQUIRE(position.y == 2.0f);
	}

	SECTION("component type is deduced from the argument")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		const Position position{ 1.0f, 2.0f };
		auto& stored = registry.AddComponent(entity, position);

		static_assert(std::is_same_v<decltype(stored), Position&>);
		CHECK(stored.x == 1.0f);
		CHECK(stored.y == 2.0f);
	}

	SECTION("deduced overload accepts rvalue components")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		auto& stored = registry.AddComponent(entity, Position{ 3.0f, 4.0f });

		CHECK(stored.x == 3.0f);
		CHECK(stored.y == 4.0f);
	}

	SECTION("deduced overload keeps separate storages per component type")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		auto& position = registry.AddComponent(entity, Position{ 1.0f, 2.0f });
		auto& velocity = registry.AddComponent(entity, Velocity{ 3.0f, 4.0f });

		CHECK(position.x == 1.0f);
		CHECK(velocity.dx == 3.0f);
	}

	SECTION("explicitly specified type with a ready component still works")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		auto& stored = registry.AddComponent<Position>(entity, Position{ 5.0f, 6.0f });

		CHECK(stored.x == 5.0f);
		CHECK(stored.y == 6.0f);
	}
}

TEST_CASE("Registry: component access", kTag)
{
	SECTION("GetComponent returns the stored component")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		auto& added = registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		auto& stored = registry.GetComponent<Position>(entity);

		CHECK(&stored == &added);
		CHECK(stored.x == 1.0f);
		CHECK(stored.y == 2.0f);
	}

	SECTION("GetComponent from a const registry returns const reference")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 3.0f, 4.0f);

		const Registry& constRegistry = registry;
		const auto& stored = constRegistry.GetComponent<Position>(entity);

		static_assert(std::is_same_v<decltype(stored), const Position&>);
		CHECK(stored.x == 3.0f);
	}

	SECTION("HasComponent reflects component presence")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		CHECK_FALSE(registry.HasComponent<Position>(entity));

		registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		CHECK(registry.HasComponent<Position>(entity));
		CHECK_FALSE(registry.HasComponent<Velocity>(entity));
	}

	SECTION("Each visits only entities having all requested components")
	{
		Registry registry;

		const auto both = registry.CreateEntity();
		registry.AddComponent<Position>(both, 1.0f, 2.0f);
		registry.AddComponent<Velocity>(both, 3.0f, 4.0f);

		const auto onlyPosition = registry.CreateEntity();
		registry.AddComponent<Position>(onlyPosition, 5.0f, 6.0f);

		auto visited = 0;
		registry.Each<Position, Velocity>(
			[&visited](ecs::Entity, Position& position, Velocity& velocity) {
				++visited;
				position.x += velocity.dx;
			});

		CHECK(visited == 1);
		CHECK(registry.GetComponent<Position>(both).x == 4.0f);
		CHECK(registry.GetComponent<Position>(onlyPosition).x == 5.0f);
	}

	SECTION("const Each reads components without mutation")
	{
		Registry registry;

		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 7.0f, 8.0f);

		const Registry& constRegistry = registry;
		float sum = 0.0f;
		constRegistry.Each<Position>(
			[&sum](ecs::Entity, const Position& position) {
				sum += position.x + position.y;
			});

		CHECK(sum == 15.0f);
	}

	SECTION("Each with a component type that has no storage visits nothing")
	{
		Registry registry;

		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		auto visited = 0;
		registry.Each<Position, Velocity>(
			[&visited](ecs::Entity, Position&, Velocity&) { ++visited; });

		CHECK(visited == 0);
	}
}

TEST_CASE("Registry: FindComponent", kTag)
{
	SECTION("returns nullptr when the component type has no storage")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		CHECK(registry.FindComponent<Position>(entity) == nullptr);
		CHECK(std::as_const(registry).FindComponent<Position>(entity) == nullptr);
	}

	SECTION("returns nullptr when the entity lacks the component")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Velocity>(entity, 1.0f, 2.0f);

		CHECK(registry.FindComponent<Position>(entity) == nullptr);
	}

	SECTION("returns a mutable pointer to the stored component")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		auto& added = registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		auto* found = registry.FindComponent<Position>(entity);

		REQUIRE(found != nullptr);
		CHECK(found == &added);

		found->x = 10.0f;
		CHECK(registry.GetComponent<Position>(entity).x == 10.0f);
	}

	SECTION("const registry returns a pointer to const")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 3.0f, 4.0f);

		const auto& constRegistry = registry;
		const auto* found = constRegistry.FindComponent<Position>(entity);

		static_assert(std::is_same_v<decltype(found), const Position*>);
		REQUIRE(found != nullptr);
		CHECK(found->x == 3.0f);
	}

	SECTION("destroyed entity is not found")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		registry.DestroyEntity(entity);

		CHECK(registry.FindComponent<Position>(entity) == nullptr);
	}
}

TEST_CASE("Registry: RemoveComponent", kTag)
{
	SECTION("removes the component and excludes the entity from Each")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		registry.RemoveComponent<Position>(entity);

		CHECK_FALSE(registry.HasComponent<Position>(entity));

		auto visited = 0;
		registry.Each<Position>([&visited](ecs::Entity, Position&) { ++visited; });
		CHECK(visited == 0);
	}

	SECTION("is a no-op when the component is absent")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();

		CHECK_NOTHROW(registry.RemoveComponent<Position>(entity));
		CHECK_NOTHROW(registry.RemoveComponent<Velocity>(entity));
	}

	SECTION("component can be added again after removal")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);

		registry.RemoveComponent<Position>(entity);
		auto& position = registry.AddComponent<Position>(entity, 3.0f, 4.0f);

		CHECK(position.x == 3.0f);
		CHECK(position.y == 4.0f);
		CHECK(registry.HasComponent<Position>(entity));
	}

	SECTION("removing one component keeps the others")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);
		registry.AddComponent<Velocity>(entity, 3.0f, 4.0f);

		registry.RemoveComponent<Velocity>(entity);

		CHECK(registry.HasComponent<Position>(entity));
		CHECK(registry.GetComponent<Position>(entity).x == 1.0f);
		CHECK_FALSE(registry.HasComponent<Velocity>(entity));
	}
}

TEST_CASE("Registry: DestroyEntity", kTag)
{
	SECTION("entity is no longer alive after destruction")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.DestroyEntity(entity);
		CHECK_FALSE(registry.IsEntityAliveUnchecked(entity));
	}

	SECTION("destroying entity without components is a no-op")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		CHECK_NOTHROW(registry.DestroyEntity(entity));
	}

	SECTION("destroying entity removes its component — recycled index can receive new component")
	{
		// Регрессионный тест: до исправления DestroyEntity не чистил хранилища.
		// После переиспользования индекса ContainsIndex возвращал true для новой сущности,
		// и assert в Emplace блокировал добавление компонента.
		Registry registry;

		const auto e1 = registry.CreateEntity();
		registry.AddComponent<Position>(e1, 1.0f, 2.0f);
		registry.DestroyEntity(e1);

		// Создаём новую сущность — она получит переиспользованный индекс e1.
		const auto e2 = registry.CreateEntity();
		REQUIRE(e2.index() == e1.index());

		// Добавление компонента не должно падать на assert.
		auto& pos = registry.AddComponent<Position>(e2, 3.0f, 4.0f);
		CHECK(pos.x == 3.0f);
		CHECK(pos.y == 4.0f);
	}

	SECTION("destroying entity removes components of all types")
	{
		Registry registry;

		const auto e = registry.CreateEntity();
		registry.AddComponent<Position>(e, 1.0f, 2.0f);
		registry.AddComponent<Velocity>(e, 3.0f, 4.0f);
		registry.DestroyEntity(e);

		// Оба хранилища почищены — переиспользование индекса работает для обоих типов.
		const auto e2 = registry.CreateEntity();
		REQUIRE(e2.index() == e.index());

		CHECK_NOTHROW(registry.AddComponent<Position>(e2, 5.0f, 6.0f));
		CHECK_NOTHROW(registry.AddComponent<Velocity>(e2, 7.0f, 8.0f));
	}

	SECTION("destroying entity does not affect components of other entities")
	{
		Registry registry;

		const auto e1 = registry.CreateEntity();
		const auto e2 = registry.CreateEntity();

		registry.AddComponent<Position>(e1, 1.0f, 2.0f);
		registry.AddComponent<Position>(e2, 3.0f, 4.0f);

		registry.DestroyEntity(e1);

		// e2 и его компонент не пострадали.
		CHECK(registry.IsEntityAliveUnchecked(e2));

		// Переиспользуем индекс e1 и добавляем компонент — e2 по-прежнему в хранилище.
		const auto e3 = registry.CreateEntity();
		REQUIRE(e3.index() == e1.index());
		registry.AddComponent<Position>(e3, 5.0f, 6.0f);

		CHECK(registry.IsEntityAliveUnchecked(e2));
	}
}

TEST_CASE("Registry: stale entity handle", kTag)
{
	SECTION("stale handle sees no components after destruction")
	{
		Registry registry;
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, 1.0f, 2.0f);
		registry.AddComponent<Velocity>(entity, 3.0f, 4.0f);

		registry.DestroyEntity(entity);

		CHECK_FALSE(registry.IsEntityAliveUnchecked(entity));
		CHECK_FALSE(registry.HasComponent<Position>(entity));
		CHECK_FALSE(registry.HasComponent<Velocity>(entity));
		CHECK(registry.FindComponent<Position>(entity) == nullptr);
		CHECK(registry.FindComponent<Velocity>(entity) == nullptr);
	}

	SECTION("stale handle does not see a recycled index's component")
	{
		Registry registry;

		const auto stale = registry.CreateEntity();
		registry.AddComponent<Position>(stale, 1.0f, 2.0f);
		registry.DestroyEntity(stale);

		const auto fresh = registry.CreateEntity();
		REQUIRE(fresh.index() == stale.index());
		registry.AddComponent<Position>(fresh, 10.0f, 20.0f);

		CHECK(registry.HasComponent<Position>(fresh));
		CHECK_FALSE(registry.HasComponent<Position>(stale));
		CHECK(registry.FindComponent<Position>(stale) == nullptr);
		CHECK(registry.FindComponent<Position>(fresh) != nullptr);
		CHECK(registry.GetComponent<Position>(fresh).x == 10.0f);
	}

	SECTION("stale handle cannot remove a recycled entity's component")
	{
		Registry registry;

		const auto stale = registry.CreateEntity();
		registry.AddComponent<Position>(stale, 1.0f, 2.0f);
		registry.DestroyEntity(stale);

		const auto fresh = registry.CreateEntity();
		REQUIRE(fresh.index() == stale.index());
		registry.AddComponent<Position>(fresh, 10.0f, 20.0f);

		registry.RemoveComponent<Position>(stale);

		CHECK(registry.HasComponent<Position>(fresh));
		CHECK(registry.GetComponent<Position>(fresh).x == 10.0f);
	}

	SECTION("stale handle cannot destroy a recycled entity")
	{
		Registry registry;

		const auto stale = registry.CreateEntity();
		registry.DestroyEntity(stale);

		const auto fresh = registry.CreateEntity();
		REQUIRE(fresh.index() == stale.index());
		registry.AddComponent<Position>(fresh, 10.0f, 20.0f);

		registry.DestroyEntity(stale);

		CHECK(registry.IsEntityAliveUnchecked(fresh));
		CHECK(registry.HasComponent<Position>(fresh));
		CHECK(registry.GetComponent<Position>(fresh).x == 10.0f);
	}

	SECTION("Each visits only the live entity after index recycling")
	{
		Registry registry;

		const auto stale = registry.CreateEntity();
		registry.AddComponent<Position>(stale, 1.0f, 2.0f);
		registry.DestroyEntity(stale);

		const auto fresh = registry.CreateEntity();
		REQUIRE(fresh.index() == stale.index());
		registry.AddComponent<Position>(fresh, 10.0f, 20.0f);

		auto visited = 0;
		ecs::Entity visitedEntity = ecs::Entity::Null();
		registry.Each<Position>([&visited, &visitedEntity](ecs::Entity entity, const Position&) {
			++visited;
			visitedEntity = entity;
		});

		CHECK(visited == 1);
		CHECK(visitedEntity == fresh);
	}
}
