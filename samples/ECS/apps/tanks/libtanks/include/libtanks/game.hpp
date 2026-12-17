#pragma once

#include "ecs.hpp"
#include "libtanks/components.hpp"
#include "libtanks/player_input.hpp"

namespace libtanks::game
{

// Координатор симуляции: хранит реестр, создаёт сущности и задаёт порядок систем.
class World
{
public:
	// Создаёт танк со скоростью 0: без SetPlayerInput он стоит на месте.
	// Коллайдер танка — квадрат kTankSize × kTankSize.
	ecs::Entity CreateTank(Position position);

	// Создаёт стену в заданной позиции: Position, Wall и BoxCollider.
	ecs::Entity CreateWall(Position position);

	// Задаёт намерения игрока для сущности. Сущность должна быть жива. Добавляет
	// PlayerInput, если его нет, поэтому вызывать нужно вне Update и вне Each.
	void SetPlayerInput(ecs::Entity entity, const PlayerInput& input);

	// Создаёт снаряд на срезе ствола танка, летящий в его текущем направлении.
	// Коллайдер снаряда — квадрат kProjectileSize × kProjectileSize.
	ecs::Entity SpawnProjectile(ecs::Entity tank);

	// Выполняет шаг симуляции: контроль, выстрелы, движение, столкновения
	// снарядов и время жизни.
	void Update(float deltaSeconds);

	// Только чтение: изменения мира идут через методы World.
	const ecs::Registry& GetRegistry() const noexcept;

private:
	// Гасит shoot у всех PlayerInput и создаёт снаряды. Спавн идёт после обхода:
	// внутри Each нельзя менять структуру реестра.
	void SpawnShots();

	ecs::Registry m_registry;
};

} // namespace libtanks::game
