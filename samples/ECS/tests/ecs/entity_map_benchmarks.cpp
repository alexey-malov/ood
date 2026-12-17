#include <boost/unordered/unordered_flat_map.hpp>
#include <cassert>
#include <catch2/benchmark/catch_benchmark_all.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <numeric>
#include <random>
#include <unordered_map>
#include <vector>

#include "ecs.hpp"

namespace
{
constexpr auto kMapBenchmarkTag = "[EntityMap][benchmark]";
using ecs::Entity;
using ecs::EntityManager;

// Создаёт N сущностей и возвращает их список.
std::vector<Entity> CreateEntities(EntityManager& manager, int n)
{
	std::vector<Entity> entities;
	entities.reserve(static_cast<std::size_t>(n));
	for (int i = 0; i < n; ++i)
		entities.push_back(manager.Create());
	return entities;
}

// Возвращает перемешанную копию индексов [0, n).
std::vector<std::size_t> ShuffledIndices(int n, std::uint32_t seed)
{
	std::vector<std::size_t> indices(static_cast<std::size_t>(n));
	std::iota(indices.begin(), indices.end(), std::size_t{ 0 });
	std::mt19937 rng{ seed };
	std::shuffle(indices.begin(), indices.end(), rng);
	return indices;
}

constexpr std::uint32_t kSeed = 42;

} // namespace

// Параметризованная функция, запускающая все три сценария для заданного N.
// Вынесена как шаблон, чтобы не дублировать код для N=1000 и N=10000.
template <int N>
void RunMapBenchmarks()
{
	EntityManager manager;
	const auto entities = CreateEntities(manager, N);

	// Случайный порядок ключей для lookup и erase — генерируется один раз.
	const auto shuffled = ShuffledIndices(N, kSeed);

	// --- Insert ---
	SECTION("insert")
	{
		// Контейнеры объявлены вне measure — аллокация буфера не замеряется.
		std::unordered_map<Entity, int> stdMap;
		stdMap.reserve(static_cast<std::size_t>(N));

		boost::unordered_flat_map<Entity, int> boostMap;
		boostMap.reserve(static_cast<std::size_t>(N));

		BENCHMARK_ADVANCED("std::unordered_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				stdMap.clear();
				for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
					stdMap.emplace(entities[i], static_cast<int>(i));
				return stdMap.size();
			});
		};

		BENCHMARK_ADVANCED("boost::unordered_flat_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				boostMap.clear();
				for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
					boostMap.emplace(entities[i], static_cast<int>(i));
				return boostMap.size();
			});
		};
	}

	// --- Lookup ---
	SECTION("lookup")
	{
		// Контейнеры заполняются в setup — только поиск попадает в measure.
		std::unordered_map<Entity, int> stdMap;
		stdMap.reserve(static_cast<std::size_t>(N));
		for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
			stdMap.emplace(entities[i], static_cast<int>(i));

		boost::unordered_flat_map<Entity, int> boostMap;
		boostMap.reserve(static_cast<std::size_t>(N));
		for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
			boostMap.emplace(entities[i], static_cast<int>(i));

		BENCHMARK_ADVANCED("std::unordered_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				int sum = 0;
				for (const auto idx : shuffled)
				{
					auto it = stdMap.find(entities[idx]);
					assert(it != stdMap.end());
					sum += it->second;
				}
				return sum;
			});
		};

		BENCHMARK_ADVANCED("boost::unordered_flat_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				int sum = 0;
				for (const auto idx : shuffled)
				{
					auto it = boostMap.find(entities[idx]);
					assert(it != boostMap.end());
					sum += it->second;
				}
				return sum;
			});
		};
	}

	// --- Erase ---
	SECTION("erase")
	{
		std::unordered_map<Entity, int> stdMap;
		stdMap.reserve(static_cast<std::size_t>(N));

		boost::unordered_flat_map<Entity, int> boostMap;
		boostMap.reserve(static_cast<std::size_t>(N));

		BENCHMARK_ADVANCED("std::unordered_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				stdMap.clear();
				for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
					stdMap.emplace(entities[i], static_cast<int>(i));
				for (const auto idx : shuffled)
					stdMap.erase(entities[idx]);
				return stdMap.size();
			});
		};

		BENCHMARK_ADVANCED("boost::unordered_flat_map")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				boostMap.clear();
				for (std::size_t i = 0; i < static_cast<std::size_t>(N); ++i)
					boostMap.emplace(entities[i], static_cast<int>(i));
				for (const auto idx : shuffled)
					boostMap.erase(entities[idx]);
				return boostMap.size();
			});
		};
	}
}

TEST_CASE("Entity as map key - std::unordered_map vs boost::unordered_flat_map", kMapBenchmarkTag)
{
	SECTION("N=1000") { RunMapBenchmarks<1000>(); }
	SECTION("N=10000") { RunMapBenchmarks<10000>(); }
}
