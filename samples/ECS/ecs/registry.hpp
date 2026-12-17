#pragma once

#include "detail/component_storage.hpp"
#include "entity_manager.hpp"

#include <boost/unordered/unordered_flat_map.hpp>
#include <cassert>
#include <functional>
#include <memory>
#include <tuple>
#include <type_traits>
#include <typeindex>
#include <utility>

namespace ecs
{

// Компонентом считается только явно объявленный class/struct. Это отсекает
// случайную дедукцию от литералов и встроенных типов: registry.AddComponent(entity, 0u).
template <typename T>
concept Component = std::is_class_v<std::remove_cvref_t<T>>;

namespace detail
{

template <typename... PointerTypes>
constexpr bool AllNonNull(const std::tuple<PointerTypes...>& pointers) noexcept
{
	return std::apply([](auto*... pointer) { return ((pointer != nullptr) && ...); }, pointers);
}

} // namespace detail

class Registry
{
public:
	Entity CreateEntity()
	{
		return m_entityManager.Create();
	}

	bool IsEntityAliveUnchecked(Entity entity) const noexcept
	{
		return m_entityManager.IsAliveUnchecked(entity);
	}

	void DestroyEntity(Entity entity)
	{
		for (auto& [_, storage] : m_componentStorages)
			storage->Remove(entity);
		m_entityManager.Destroy(entity);
	}

	template <typename ComponentType, typename... Args>
	ComponentType& AddComponent(Entity entity, Args&&... args)
	{
		assert(m_entityManager.IsAliveUnchecked(entity) && "Entity is not alive");
		auto& storage = GetOrCreateComponentStorage<ComponentType>();
		return storage.Emplace(entity, std::forward<Args>(args)...);
	}

	// Добавляет уже готовый компонент, тип выводится из аргумента:
	// registry.AddComponent(entity, position) вместо registry.AddComponent<Position>(entity, position).
	template <Component ComponentType>
	std::remove_cvref_t<ComponentType>& AddComponent(Entity entity, ComponentType&& component)
	{
		assert(m_entityManager.IsAliveUnchecked(entity) && "Entity is not alive");
		auto& storage = GetOrCreateComponentStorage<std::remove_cvref_t<ComponentType>>();
		return storage.Emplace(entity, std::forward<ComponentType>(component));
	}

	// Возвращает ссылку на компонент сущности.
	//
	// Ссылка действительна, пока у сущности есть компонент и в хранилище этого
	// типа не было структурных изменений: AddComponent, RemoveComponent или
	// DestroyEntity любой сущности с этим компонентом. После них ссылка может
	// стать висячей или указывать на компонент другой сущности, поэтому её нужно
	// получать заново.
	template <typename ComponentType>
	ComponentType& GetComponent(Entity entity)
	{
		auto* storage = FindComponentStorage<ComponentType>();
		assert(storage != nullptr && storage->Contains(entity) && "Component for this entity does not exist");
		return storage->Get(entity);
	}

	template <typename ComponentType>
	const ComponentType& GetComponent(Entity entity) const
	{
		const auto* storage = FindComponentStorage<ComponentType>();
		assert(storage != nullptr && storage->Contains(entity) && "Component for this entity does not exist");
		return storage->Get(entity);
	}

	// Указатель на компонент сущности или nullptr, если его нет.
	// Контракт тот же, что у GetComponent: указатель действителен до структурного
	// изменения хранилища этого типа — AddComponent, RemoveComponent или
	// DestroyEntity любой сущности с этим компонентом. После них он может стать
	// висячим или указывать на компонент другой сущности, поэтому его нужно
	// получать заново.
	template <typename ComponentType>
	ComponentType* FindComponent(Entity entity) noexcept
	{
		return const_cast<ComponentType*>(std::as_const(*this).FindComponent<ComponentType>(entity));
	}

	template <typename ComponentType>
	const ComponentType* FindComponent(Entity entity) const noexcept
	{
		auto* storage = FindComponentStorage<ComponentType>();
		if (storage == nullptr)
		{
			return nullptr;
		}

		return storage->Find(entity);
	}

	template <typename ComponentType>
	bool HasComponent(Entity entity) const
	{
		const auto* storage = FindComponentStorage<ComponentType>();
		return storage != nullptr && storage->Contains(entity);
	}

	// Удаляет компонент, если он есть у сущности. Идемпотентно.
	// Инвалидирует ссылки на компоненты этого типа (см. GetComponent).
	template <typename ComponentType>
	void RemoveComponent(Entity entity)
	{
		if (auto* storage = FindComponentStorage<ComponentType>())
		{
			storage->Remove(entity);
		}
	}

	// Обходит сущности, у которых есть все перечисленные компоненты.
	// Внутри функции нельзя добавлять или удалять компоненты.
	// Не-const версия — обёртка над const: const Each отдаёт константные ссылки,
	// а объекты в хранилище не константны (вызов идёт на не-const Registry),
	// поэтому обратный const_cast корректен и не создаёт UB.
	// Во время обхода Each нельзя добавлять и удалять
	// компоненты и уничтожать сущности.
	// Значения существующих компонентов изменять можно.
	template <typename ComponentType, typename... ComponentTypes, typename Function>
	void Each(Function&& function)
	{
		std::as_const(*this).Each<ComponentType, ComponentTypes...>(
			[&function](Entity entity, const ComponentType& component, const ComponentTypes&... others) {
				std::invoke(function, entity, const_cast<ComponentType&>(component), const_cast<ComponentTypes&>(others)...);
			});
	}

	template <typename ComponentType, typename... ComponentTypes, typename Function>
	void Each(Function&& function) const
	{
		const auto* storage = FindComponentStorage<ComponentType>();
		if (storage == nullptr)
		{
			return;
		}

		const auto otherStorages = std::tuple{ FindComponentStorage<ComponentTypes>()... };
		if (!detail::AllNonNull(otherStorages))
		{
			return;
		}

		for (const auto entity : storage->Entities())
		{
			const auto components = std::apply(
				[&](const auto*... storages) {
					return std::tuple{ &storage->Get(entity), storages->Find(entity)... };
				},
				otherStorages);

			if (!detail::AllNonNull(components))
			{
				continue;
			}

			std::apply([&](const auto*... pointers) { std::invoke(function, entity, *pointers...); }, components);
		}
	}

private:
	template <typename ComponentType>
	detail::ComponentStorage<ComponentType>* FindComponentStorage() noexcept
	{
		const std::type_index typeIndex(typeid(ComponentType));
		auto it = m_componentStorages.find(typeIndex);
		if (it == m_componentStorages.end())
		{
			return nullptr;
		}
		return static_cast<detail::ComponentStorage<ComponentType>*>(it->second.get());
	}

	template <typename ComponentType>
	const detail::ComponentStorage<ComponentType>* FindComponentStorage() const noexcept
	{
		const std::type_index typeIndex(typeid(ComponentType));
		const auto it = m_componentStorages.find(typeIndex);
		if (it == m_componentStorages.end())
		{
			return nullptr;
		}
		return static_cast<const detail::ComponentStorage<ComponentType>*>(it->second.get());
	}

	template <typename ComponentType>
	detail::ComponentStorage<ComponentType>& GetOrCreateComponentStorage()
	{
		if (auto* existing = FindComponentStorage<ComponentType>())
		{
			return *existing;
		}

		const std::type_index typeIndex(typeid(ComponentType));
		auto storage = std::make_unique<detail::ComponentStorage<ComponentType>>();
		auto& ref = *storage;
		m_componentStorages.emplace(typeIndex, std::move(storage));
		return ref;
	}

	EntityManager m_entityManager;
	boost::unordered_flat_map<std::type_index, std::unique_ptr<detail::IComponentStorage>> m_componentStorages;
};

} // namespace ecs
