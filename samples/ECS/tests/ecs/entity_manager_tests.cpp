#include <catch2/catch_test_macros.hpp>

#include "ecs.hpp"

namespace
{
constexpr auto kEntityManagerTag = "[EntityManager]";
using ecs::Entity;
using ecs::EntityManager;
} // namespace

TEST_CASE("Create/Destroy/IsAliveUnchecked", kEntityManagerTag)
{
	SECTION("default-constructed Entity is not alive")
	{
		EntityManager manager;
		CHECK_FALSE(manager.IsAliveUnchecked(Entity::Null()));
	}

	SECTION("created entity is alive")
	{
		EntityManager manager;
		const auto e = manager.Create();
		CHECK(manager.IsAliveUnchecked(e));
	}

	SECTION("two created entities are unique")
	{
		EntityManager manager;
		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		CHECK(e1 != e2);
	}

	SECTION("destroyed entity is not alive")
	{
		EntityManager manager;
		const auto e = manager.Create();
		manager.Destroy(e);
		CHECK_FALSE(manager.IsAliveUnchecked(e));
	}

	SECTION("destroying already dead entity is a no-op")
	{
		EntityManager manager;
		const auto e = manager.Create();
		manager.Destroy(e);
		CHECK_NOTHROW(manager.Destroy(e));
		CHECK_FALSE(manager.IsAliveUnchecked(e));
	}

	SECTION("destroying Null entity is a no-op")
	{
		EntityManager manager;
		CHECK_NOTHROW(manager.Destroy(Entity::Null()));
	}

	SECTION("recycled index gets new generation - old handle becomes dead")
	{
		EntityManager manager;
		const auto e1 = manager.Create();
		manager.Destroy(e1);

		const auto e2 = manager.Create();
		REQUIRE(manager.IsAliveUnchecked(e2));
		CHECK_FALSE(manager.IsAliveUnchecked(e1));
		CHECK(e1 != e2);
	}

	SECTION("multiple entities are managed independently")
	{
		EntityManager manager;
		const auto e1 = manager.Create();
		const auto e2 = manager.Create();
		const auto e3 = manager.Create();

		manager.Destroy(e2);

		CHECK(manager.IsAliveUnchecked(e1));
		CHECK_FALSE(manager.IsAliveUnchecked(e2));
		CHECK(manager.IsAliveUnchecked(e3));
	}
}
