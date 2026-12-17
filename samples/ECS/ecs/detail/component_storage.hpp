#pragma once

#include "../entity.hpp"

#include <cassert>
#include <memory>
#include <vector>

namespace ecs::detail
{

class IComponentStorage
{
public:
	virtual ~IComponentStorage() = default;
	virtual void Remove(Entity entity) = 0;
};

template <typename ComponentType>
class ComponentStorage final : public IComponentStorage
{
public:
	template <typename... Args>
	constexpr ComponentType& Emplace(Entity entity, Args&&... args)
	{
		assert(!Contains(entity) && "Component for this entity already exists");

		const auto entityIndex = entity.index();
		const auto oldIndexSize = m_entityToIndex.size();

		if (entityIndex >= oldIndexSize)
		{
			m_entityToIndex.resize(entityIndex + 1);
		}

		const auto denseIndex = static_cast<DenseIndexType>(m_components.size());

		try
		{
			m_components.emplace_back(std::forward<Args>(args)...);
			m_entities.push_back(entity);
		}
		catch (...)
		{
			// Если компонент был добавлен, но push_back(entity) бросил — откатываем компонент.
			// DenseIndexType тривиален, resize noexcept.
			if (m_components.size() != denseIndex)
				m_components.pop_back();
			m_entityToIndex.resize(oldIndexSize);
			throw;
		}

		// Записываем в m_entityToIndex только после успешного добавления в оба вектора.
		m_entityToIndex[entityIndex] = denseIndex;
		return m_components.back();
	}

	constexpr bool Contains(Entity entity) const noexcept
	{
		return FindDenseIndex(entity) != nullptr;
	}

	// Указатель на компонент сущности или nullptr, если его нет.
	// Действителен до структурного изменения этого хранилища: Emplace или Remove.
	// Remove переносит последний компонент на место удалённого и уничтожает
	// последний элемент: указатель на удалённый компонент начинает указывать на
	// другой компонент, а указатель на последний элемент становится висячим.
	constexpr ComponentType* Find(Entity entity) noexcept
	{
		const auto* denseIndex = FindDenseIndex(entity);
		return denseIndex != nullptr ? &m_components[*denseIndex] : nullptr;
	}

	constexpr const ComponentType* Find(Entity entity) const noexcept
	{
		const auto* denseIndex = FindDenseIndex(entity);
		return denseIndex != nullptr ? &m_components[*denseIndex] : nullptr;
	}

	constexpr ComponentType& Get(Entity entity) noexcept
	{
		assert(Contains(entity));
		return m_components[m_entityToIndex[entity.index()]];
	}

	constexpr const ComponentType& Get(Entity entity) const noexcept
	{
		assert(Contains(entity));
		return m_components[m_entityToIndex[entity.index()]];
	}

	constexpr const std::vector<Entity>& Entities() const noexcept
	{
		return m_entities;
	}

	void Remove(Entity entity) override
	{
		const auto* denseIndexPtr = FindDenseIndex(entity);
		if (denseIndexPtr == nullptr)
		{
			return;
		}

		// Копируем индекс до изменений: указатель ссылается внутрь m_entityToIndex.
		const auto denseIndex = *denseIndexPtr;
		const auto lastDenseIndex = static_cast<DenseIndexType>(m_components.size() - 1);

		if (denseIndex != lastDenseIndex)
		{
			const auto movedEntity = m_entities[lastDenseIndex];

			// Перемещаем последний компонент в позицию удаляемого компонента, чтобы сохранить плотность массива.
			m_components[denseIndex] = std::move(m_components[lastDenseIndex]);
			// Обновляем соответствующую сущность, чтобы она указывала на новый индекс.
			m_entities[denseIndex] = movedEntity;
			// Обновляем отображение сущности на индекс для перемещённой сущности.
			m_entityToIndex[movedEntity.index()] = denseIndex;
		}
		m_components.pop_back();
		m_entities.pop_back();
	}

private:
	using DenseIndexType = Entity::IndexType;

	// Указатель на элемент m_entityToIndex или nullptr, если компонента нет.
	// Проверяет границы и совпадение entity: индекс мог быть переиспользован.
	constexpr const DenseIndexType* FindDenseIndex(Entity entity) const noexcept
	{
		const auto entityIndex = entity.index();
		if (entityIndex >= m_entityToIndex.size())
		{
			return nullptr;
		}

		const auto* denseIndex = &m_entityToIndex[entityIndex];
		if (*denseIndex >= m_components.size() || m_entities[*denseIndex] != entity)
		{
			return nullptr;
		}

		return denseIndex;
	}

	std::vector<Entity> m_entities;
	std::vector<ComponentType> m_components;
	std::vector<DenseIndexType> m_entityToIndex;
};

} // namespace ecs::detail
