#pragma once

#include "entity.hpp"

#include <cassert>
#include <cstddef>
#include <vector>

namespace ecs
{

class EntityManager final
{
	constexpr static std::size_t DefaultCapacity = 1024;

public:
	constexpr EntityManager()
	{
		m_generations.reserve(DefaultCapacity);
		m_freeIndices.reserve(DefaultCapacity);

		// Индекс 0 зарезервирован для пустой (невалидной) сущности Entity{}.
		// Поэтому реальные сущности начинают получать индексы с 1.
		m_generations.push_back(0);
	}

	constexpr Entity Create()
	{
		if (!m_freeIndices.empty())
		{
			// Если есть ранее освобождённые индексы, переиспользуем один из них.
			// Текущее поколение этого индекса уже было увеличено при удалении
			// предыдущей сущности, поэтому новый Entity не совпадёт со старым.
			const auto index = m_freeIndices.back();
			m_freeIndices.pop_back();

			assert(index < m_generations.size());
			return Entity(index, m_generations[index]);
		}

		// Если свободных индексов нет, выделяем новый индекс в конце массива.
		// Для впервые используемого индекса поколение начинается с нуля.
		const auto index = static_cast<Entity::IndexType>(m_generations.size());
		m_generations.push_back(0);
		return Entity(index, 0);
	}

	constexpr void Destroy(Entity entity)
	{
		if (IsAliveUnchecked(entity))
		{
			// При удалении сущности увеличиваем поколение, связанное с её индексом.
			// Благодаря этому все ранее выданные Entity с тем же индексом и старым поколением
			// перестают считаться валидными. Освободившийся индекс помещаем в список свободных,
			// чтобы в дальнейшем переиспользовать его при создании новой сущности.
			assert(entity.index() < m_generations.size());
			m_generations[entity.index()]++;

			// Делаем допущение, что счётчик индексов не переполнится
			assert(m_generations[entity.index()] != 0);

			m_freeIndices.push_back(entity.index());
		}
	}

	// Сбрасывает менеджер в начальное состояние за O(1).
	// Postcondition: все Entity, выданные до вызова Reset(), становятся невалидными.
	// Обращение к ним через IsAliveUnchecked() или Destroy() после Reset() — нарушение контракта.
	constexpr void Reset() noexcept
	{
		m_generations.clear();
		assert(m_generations.capacity() > 0);
		// Индекс 0 зарезервирован для пустой (невалидной) сущности Entity{}.
		// push_back здесь не выбросит исключение, так как clear не меняет capacity
		m_generations.push_back(0);
		m_freeIndices.clear();
		// Capacity обоих векторов сохраняется — повторных аллокаций нет.
	}

	constexpr bool IsAliveUnchecked(Entity entity) const noexcept
	{
		// При правильной работе с EntityManager, индекс сущности всегда должен быть меньше размера массива поколений.
		assert((!entity || (entity.index() < m_generations.size())) && "Entity index is out of bounds");

		// Сущность считается живой, если:
		// 1. у неё ненулевой индекс
		// 2. её индекс находится в пределах массива поколений;
		// 3. сохранённое в Entity поколение совпадает с текущим поколением этого индекса.
		// Несовпадение поколения означает, что сущность с таким индексом уже была удалена,
		// а индекс мог быть повторно использован для другой сущности.
		return entity && (m_generations[entity.index()] == entity.generation());
	}

private:
	std::vector<Entity::IndexType> m_freeIndices;
	std::vector<Entity::GenerationType> m_generations;
};

} // namespace ecs
