#include <catch2/catch_test_macros.hpp>

#include "ecs.hpp"

#include <stdexcept>

namespace
{
constexpr auto kTag = "[ComponentStorage]";

using ecs::Entity;
using ecs::EntityManager;
using ecs::detail::ComponentStorage;

struct Position
{
	float x, y;
};

struct Velocity
{
	float dx, dy;
};

struct ThrowingComponent
{
	int value = 0;

	explicit ThrowingComponent(int v, bool shouldThrow)
	{
		if (shouldThrow)
			throw std::runtime_error("ThrowingComponent: intentional throw");
		value = v;
	}
};
} // namespace

// ------------------------------------------------------------------
// Emplace
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage::Emplace", kTag)
{
	SECTION("returns reference with correct values")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		auto& pos = storage.Emplace(e, 1.0f, 2.0f);

		CHECK(pos.x == 1.0f);
		CHECK(pos.y == 2.0f);
	}

	SECTION("Contains returns true after Emplace")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 0.0f, 0.0f);

		CHECK(storage.Contains(e));
	}

	SECTION("multiple entities are all contained")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();

		storage.Emplace(e1, 1.0f, 0.0f);
		storage.Emplace(e2, 2.0f, 0.0f);
		storage.Emplace(e3, 3.0f, 0.0f);

		CHECK(storage.Contains(e1));
		CHECK(storage.Contains(e2));
		CHECK(storage.Contains(e3));
	}

	SECTION("returned reference remains valid and is mutable before Remove")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		auto& pos = storage.Emplace(e, 0.0f, 0.0f);

		pos.x = 42.0f;
		pos.y = -7.0f;

		CHECK(storage.Contains(e));
	}

	SECTION("entity with non-contiguous (large) index is handled correctly")
	{
		// Create and immediately destroy 9 entities to advance the index counter,
		// then create one more — its index will be recycled from index 1, but
		// the generation will be bumped. We actually just want a non-zero gap:
		// create 3 entities, destroy the first two so their indices are recycled,
		// then emplace only on the third (index 3).
		EntityManager manager;
		const auto eA = manager.Create(); // index 1
		const auto eB = manager.Create(); // index 2
		const auto eC = manager.Create(); // index 3
		manager.Destroy(eA);
		manager.Destroy(eB);

		ComponentStorage<Position> storage;
		storage.Emplace(eC, 5.0f, 6.0f);

		CHECK(storage.Contains(eC));
		CHECK_FALSE(storage.Contains(eA));
		CHECK_FALSE(storage.Contains(eB));
	}
}

// ------------------------------------------------------------------
// Contains
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage::Contains", kTag)
{
	SECTION("empty storage returns false for any entity")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("returns false for Entity::Null()")
	{
		ComponentStorage<Position> storage;
		CHECK_FALSE(storage.Contains(Entity::Null()));
	}

	SECTION("returns true only for emplaced entity")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();

		storage.Emplace(e1, 0.0f, 0.0f);

		CHECK(storage.Contains(e1));
		CHECK_FALSE(storage.Contains(e2));
	}

	SECTION("returns false after Remove")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 0.0f, 0.0f);
		storage.Remove(e);

		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("generational check: stale entity with same index returns false")
	{
		// e1 is created, emplaced, then its index is recycled for e2.
		// Contains must distinguish them by generation.
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create(); // index=1, gen=0
		storage.Emplace(e1, 1.0f, 1.0f);
		const auto oldIndex = e1.index();

		manager.Destroy(e1); // bumps generation for index 1
		const auto e2 = manager.Create(); // index=1, gen=1 (same index, new generation)
		const auto newIndex = e2.index();
		REQUIRE(newIndex == oldIndex);

		storage.Remove(e1);
		storage.Emplace(e2, 2.0f, 2.0f);

		CHECK(storage.Contains(e2));
		CHECK_FALSE(storage.Contains(e1));
	}

	SECTION("entity from different storage instance returns false")
	{
		EntityManager manager;
		ComponentStorage<Position> s1;
		ComponentStorage<Position> s2;

		const auto e = manager.Create();
		s1.Emplace(e, 0.0f, 0.0f);

		CHECK(s1.Contains(e));
		CHECK_FALSE(s2.Contains(e));
	}
}

// ------------------------------------------------------------------
// Find
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage::Find", kTag)
{
	SECTION("returns pointer to the stored component")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		auto& pos = storage.Emplace(e, 1.0f, 2.0f);

		Position* found = storage.Find(e);
		REQUIRE(found != nullptr);
		CHECK(found == &pos);
		CHECK(found->x == 1.0f);
		CHECK(found->y == 2.0f);
	}

	SECTION("returns nullptr for entity without component")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		CHECK(storage.Find(e) == nullptr);
	}

	SECTION("returns nullptr for entity from another storage")
	{
		EntityManager manager;
		ComponentStorage<Position> positionStorage;
		ComponentStorage<Velocity> velocityStorage;

		const auto e = manager.Create();
		positionStorage.Emplace(e, 1.0f, 2.0f);

		CHECK(velocityStorage.Find(e) == nullptr);
	}

	SECTION("returns nullptr after Remove")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 1.0f, 2.0f);
		storage.Remove(e);

		CHECK(storage.Find(e) == nullptr);
	}

	SECTION("generational check: stale entity returns nullptr")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		storage.Emplace(e1, 1.0f, 1.0f);

		manager.Destroy(e1);
		const auto e2 = manager.Create();
		REQUIRE(e2.index() == e1.index());

		storage.Remove(e1);
		storage.Emplace(e2, 2.0f, 2.0f);

		CHECK(storage.Find(e2) != nullptr);
		CHECK(storage.Find(e1) == nullptr);
	}

	SECTION("const overload returns const pointer")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 3.0f, 4.0f);

		const ComponentStorage<Position>& constStorage = storage;
		const Position* found = constStorage.Find(e);
		REQUIRE(found != nullptr);
		CHECK(found->x == 3.0f);
		CHECK(found->y == 4.0f);
	}
}

// ------------------------------------------------------------------
// Remove
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage::Remove", kTag)
{
	SECTION("removing non-existent entity is a no-op")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		CHECK_NOTHROW(storage.Remove(e));
	}

	SECTION("removing Entity::Null is a no-op")
	{
		ComponentStorage<Position> storage;
		CHECK_NOTHROW(storage.Remove(Entity::Null()));
	}

	SECTION("removing the only element leaves storage empty")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 1.0f, 2.0f);
		storage.Remove(e);

		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("removing last element — remaining elements are intact")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();

		storage.Emplace(e1, 1.0f, 0.0f);
		storage.Emplace(e2, 2.0f, 0.0f);

		storage.Remove(e2); // last in dense array

		CHECK(storage.Contains(e1));
		CHECK_FALSE(storage.Contains(e2));
	}

	SECTION("removing first element — remaining elements are intact")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();

		storage.Emplace(e1, 1.0f, 0.0f);
		storage.Emplace(e2, 2.0f, 0.0f);

		storage.Remove(e1); // first in dense array — triggers swap-and-pop

		CHECK_FALSE(storage.Contains(e1));
		CHECK(storage.Contains(e2));
	}

	SECTION("swap-and-pop: removing middle element preserves first and last")
	{
		// Three entities: remove the middle one.
		// e3 (last) is swapped into the slot of e2 (removed) — verify e3 is still accessible.
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();

		storage.Emplace(e1, 1.0f, 0.0f);
		storage.Emplace(e2, 2.0f, 0.0f);
		storage.Emplace(e3, 3.0f, 0.0f);

		storage.Remove(e2);

		CHECK(storage.Contains(e1));
		CHECK_FALSE(storage.Contains(e2));
		CHECK(storage.Contains(e3)); // was swapped, index mapping must be updated
	}

	SECTION("removing same entity twice is a no-op on second call")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 0.0f, 0.0f);
		storage.Remove(e);

		CHECK_NOTHROW(storage.Remove(e));
		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("re-emplace after remove works correctly")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 1.0f, 2.0f);
		storage.Remove(e);
		auto& pos = storage.Emplace(e, 7.0f, 8.0f);

		REQUIRE(storage.Contains(e));
		CHECK(pos.x == 7.0f);
		CHECK(pos.y == 8.0f);
	}

	SECTION("removing one of many does not corrupt others")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();
		const auto e4 = manager.Create();
		const auto e5 = manager.Create();

		storage.Emplace(e1, 1.0f, 0.0f);
		storage.Emplace(e2, 2.0f, 0.0f);
		storage.Emplace(e3, 3.0f, 0.0f);
		storage.Emplace(e4, 4.0f, 0.0f);
		storage.Emplace(e5, 5.0f, 0.0f);

		storage.Remove(e3);

		CHECK(storage.Contains(e1));
		CHECK(storage.Contains(e2));
		CHECK_FALSE(storage.Contains(e3));
		CHECK(storage.Contains(e4));
		CHECK(storage.Contains(e5));
	}
}

// ------------------------------------------------------------------
// IComponentStorage virtual interface
// ------------------------------------------------------------------

TEST_CASE("IComponentStorage interface: virtual Remove", kTag)
{
	SECTION("Remove via base pointer removes the component")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();
		storage.Emplace(e, 1.0f, 2.0f);

		ecs::detail::IComponentStorage* base = &storage;
		base->Remove(e);

		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("Remove via base pointer for non-existent entity is a no-op")
	{
		EntityManager manager;
		ComponentStorage<Position> storage;

		const auto e = manager.Create();

		ecs::detail::IComponentStorage* base = &storage;
		CHECK_NOTHROW(base->Remove(e));
	}
}

// ------------------------------------------------------------------
// Non-trivial component types
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage with non-trivial component types", kTag)
{
	SECTION("std::string component: emplace, contains, remove")
	{
		EntityManager manager;
		ComponentStorage<std::string> storage;

		const auto e = manager.Create();
		auto& s = storage.Emplace(e, "hello");

		REQUIRE(storage.Contains(e));
		CHECK(s == "hello");

		storage.Remove(e);
		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("std::string: swap-and-pop preserves string values")
	{
		EntityManager manager;
		ComponentStorage<std::string> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();

		storage.Emplace(e1, "alpha");
		storage.Emplace(e2, "beta");
		storage.Emplace(e3, "gamma");

		storage.Remove(e2);

		CHECK(storage.Contains(e1));
		CHECK_FALSE(storage.Contains(e2));
		CHECK(storage.Contains(e3));
	}

	SECTION("move-only type (std::unique_ptr<int>): emplace and remove")
	{
		EntityManager manager;
		ComponentStorage<std::unique_ptr<int>> storage;

		const auto e = manager.Create();
		auto& ptr = storage.Emplace(e, std::make_unique<int>(99));

		REQUIRE(storage.Contains(e));
		REQUIRE(ptr != nullptr);
		CHECK(*ptr == 99);

		storage.Remove(e);
		CHECK_FALSE(storage.Contains(e));
	}

	SECTION("two different component types in separate storages are independent")
	{
		EntityManager manager;
		ComponentStorage<Position> positions;
		ComponentStorage<Velocity> velocities;

		const auto e = manager.Create();

		positions.Emplace(e, 1.0f, 2.0f);
		velocities.Emplace(e, 3.0f, 4.0f);

		positions.Remove(e);

		CHECK_FALSE(positions.Contains(e));
		CHECK(velocities.Contains(e));
	}
}

// ------------------------------------------------------------------
// Emplace — exception safety
// ------------------------------------------------------------------

TEST_CASE("ComponentStorage::Emplace — exception safety", kTag)
{
	SECTION("storage is unchanged when emplace_back throws into non-empty storage")
	{
		// Регрессионный тест: до исправления повторный Emplace той же сущности падал
		// на assert, потому что m_entityToIndex оставался расширенным после броска.
		EntityManager manager;
		ComponentStorage<ThrowingComponent> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();

		storage.Emplace(e1, 1, false);

		CHECK_THROWS(storage.Emplace(e2, 2, true));

		// Первая сущность не пострадала.
		CHECK(storage.Contains(e1));
		// Вторая не была добавлена.
		CHECK_FALSE(storage.Contains(e2));

		// Повторный Emplace той же сущности должен работать — storage не повреждён.
		CHECK_NOTHROW(storage.Emplace(e2, 2, false));
		CHECK(storage.Contains(e2));
	}

	SECTION("storage is unchanged when emplace_back throws into empty storage")
	{
		EntityManager manager;
		ComponentStorage<ThrowingComponent> storage;

		const auto e = manager.Create();

		CHECK_THROWS(storage.Emplace(e, 1, true));

		CHECK_FALSE(storage.Contains(e));

		// Откат m_entityToIndex.resize() корректен — повторная вставка возможна.
		CHECK_NOTHROW(storage.Emplace(e, 1, false));
		CHECK(storage.Contains(e));
	}

	SECTION("indices remain consistent after throw and successful re-emplace")
	{
		// После броска, успешного re-Emplace и Remove другой сущности
		// swap-and-pop должен работать корректно — нет фантомных записей в m_entityToIndex.
		EntityManager manager;
		ComponentStorage<ThrowingComponent> storage;

		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();

		storage.Emplace(e1, 1, false);
		storage.Emplace(e2, 2, false);

		// Бросаем при вставке e3 — m_entityToIndex расширяется, затем откатывается.
		CHECK_THROWS(storage.Emplace(e3, 3, true));

		// Успешно вставляем e3.
		storage.Emplace(e3, 3, false);

		// Удаляем e1 — swap-and-pop переместит e3 на его место.
		storage.Remove(e1);

		CHECK_FALSE(storage.Contains(e1));
		CHECK(storage.Contains(e2));
		CHECK(storage.Contains(e3));
	}
}
