#include <cassert>
#include <catch2/benchmark/catch_benchmark_all.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <random>
#include <variant>
#include <vector>

#include "ecs.hpp"

// Обходной путь для бага GCC 15: std::visit падает с ошибкой доступа
// к внутренностям std::variant, если типы-альтернативы объявлены в анонимном namespace
// при компиляции с -fmodules-ts. Перенос в именованный namespace решает проблему.
namespace detail
{
struct CreateOp
{
};
struct DestroyOp
{
	std::size_t liveIndex;
};
using Op = std::variant<CreateOp, DestroyOp>;

// Генерирует план операций один раз в фазе setup.
// Воспроизводима: фиксированный seed, все индексы вычисляются заранее
// по виртуальному пулу, поэтому никакого ГПСЧ в горячем пути нет.
std::vector<Op> BuildOps(int initialSize, int opCount)
{
	std::mt19937 rng{ 42u };
	std::bernoulli_distribution coinFlip{ 0.5 };

	std::vector<Op> ops;
	ops.reserve(static_cast<std::size_t>(opCount));

	// Отслеживаем размер виртуального пула, чтобы корректно выбирать индексы.
	int liveCount = initialSize;

	for (int i = 0; i < opCount; ++i)
	{
		if (liveCount == 0 || coinFlip(rng))
		{
			ops.emplace_back(CreateOp{});
			++liveCount;
		}
		else
		{
			std::uniform_int_distribution<std::size_t> pick{ 0, static_cast<std::size_t>(liveCount) - 1 };
			ops.emplace_back(DestroyOp{ pick(rng) });
			--liveCount;
		}
	}

	return ops;
}
} // namespace detail

namespace
{
constexpr auto kBenchmarkTag = "[EntityManager][benchmark]";
using ecs::Entity;
using ecs::EntityManager;

constexpr int kInitialPoolSize = 1000;
constexpr int kOperationCount = 10000;

using detail::BuildOps;
using detail::CreateOp;
using detail::DestroyOp;
using detail::Op;
} // namespace

TEST_CASE("EntityManager benchmarks", kBenchmarkTag)
{
	SECTION("Create - fresh index")
	{
		// Пул монотонно растёт: каждый Create выделяет новый индекс,
		// m_freeIndices всегда пуст. Замеряем этот горячий путь.
		EntityManager manager;
		BENCHMARK("Create new entity")
		{
			return manager.Create();
		};
	}

	SECTION("Create/Destroy cycle - index recycling")
	{
		// Один свободный индекс постоянно переиспользуется.
		// Замеряем горячий путь через m_freeIndices.
		EntityManager manager;

		BENCHMARK_ADVANCED("Create/Destroy cycle")(Catch::Benchmark::Chronometer meter)
		{
			manager.Reset();
			manager.Destroy(manager.Create()); // один свободный индекс в пуле

			meter.measure([&] {
				auto e = manager.Create();
				manager.Destroy(e);
				return e;
			});
		};
	}

	SECTION("IsAliveUnchecked")
	{
		EntityManager manager;
		const auto alive = manager.Create();
		auto dead = manager.Create();
		manager.Destroy(dead);

		BENCHMARK("IsAliveUnchecked - alive entity")
		{
			return manager.IsAliveUnchecked(alive);
		};

		BENCHMARK("IsAliveUnchecked - dead entity")
		{
			return manager.IsAliveUnchecked(dead);
		};
	}

	SECTION("Mixed workload - large pool with random create/destroy")
	{
		// Генерируем план один раз до замера — никакого ГПСЧ в горячем пути.
		const auto ops = BuildOps(kInitialPoolSize, kOperationCount);

		EntityManager manager;

		// Аллокация вынесена за пределы measure — в горячем пути только clear().
		std::vector<Entity> live;
		live.reserve(static_cast<std::size_t>(kInitialPoolSize) * 2);

		BENCHMARK_ADVANCED("Mixed workload")(Catch::Benchmark::Chronometer meter)
		{
			meter.measure([&] {
				manager.Reset();
				live.clear();

				// Восстанавливаем начальный пул.
				for (int i = 0; i < kInitialPoolSize; ++i)
				{
					live.push_back(manager.Create());
				}

				// Воспроизводим заранее сгенерированный план операций.
				for (const auto& op : ops)
				{
					std::visit([&](const auto& o) {
						using T = std::decay_t<decltype(o)>;
						if constexpr (std::is_same_v<T, CreateOp>)
						{
							live.push_back(manager.Create());
						}
						else
						{
							manager.Destroy(live[o.liveIndex]);

							// Удаляем элемент из списка живых за O(1).
							assert(o.liveIndex < live.size());
							live[o.liveIndex] = live.back();
							live.pop_back();
						}
					},
						op);
				}

				return live.size();
			});
		};
	}
}
