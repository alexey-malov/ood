#include <catch2/catch_test_macros.hpp>

#include <libtanks/collision.hpp>

namespace
{
constexpr auto kTag = "[libtanks]";

using namespace libtanks::game;
} // namespace

TEST_CASE("Collision: Overlaps detects rectangle intersection", kTag)
{
	const BoxCollider box{ 40.0f, 40.0f };

	CHECK(Overlaps({ 0.0f, 0.0f }, box, { 0.0f, 0.0f }, box));
	CHECK(Overlaps({ 0.0f, 0.0f }, box, { 39.0f, 0.0f }, box));
	CHECK(Overlaps({ 0.0f, 0.0f }, box, { 39.0f, 39.0f }, box));

	// Касание границами пересечением не считается.
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, box, { 40.0f, 0.0f }, box));
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, box, { 0.0f, 40.0f }, box));
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, box, { 41.0f, 0.0f }, box));
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, box, { 0.0f, 41.0f }, box));
}

TEST_CASE("Collision: Overlaps accounts for different sizes", kTag)
{
	const BoxCollider big{ 40.0f, 40.0f };
	const BoxCollider small{ 10.0f, 10.0f };

	CHECK(Overlaps({ 0.0f, 0.0f }, big, { 24.0f, 0.0f }, small));
	CHECK(Overlaps({ 0.0f, 0.0f }, big, { 0.0f, 24.0f }, small));
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, big, { 25.0f, 0.0f }, small));
	CHECK_FALSE(Overlaps({ 0.0f, 0.0f }, big, { 0.0f, 25.0f }, small));
}

TEST_CASE("Collision: Overlaps is symmetric", kTag)
{
	const BoxCollider a{ 40.0f, 20.0f };
	const BoxCollider b{ 30.0f, 60.0f };

	CHECK(Overlaps({ 10.0f, 10.0f }, a, { 25.0f, 30.0f }, b));
	CHECK(Overlaps({ 25.0f, 30.0f }, b, { 10.0f, 10.0f }, a));

	CHECK_FALSE(Overlaps({ 10.0f, 10.0f }, a, { 50.0f, 10.0f }, b));
	CHECK_FALSE(Overlaps({ 50.0f, 10.0f }, b, { 10.0f, 10.0f }, a));
}
