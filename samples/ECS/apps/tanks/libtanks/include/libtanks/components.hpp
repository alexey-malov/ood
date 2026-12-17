#pragma once

#include "libtanks/geometry.hpp"

namespace libtanks::game
{

struct Position
{
	float x = 0.0f;
	float y = 0.0f;
};

// Прямоугольник столкновения. Центр совпадает с Position сущности,
// width/height — полные размеры.
struct BoxCollider
{
	float width = 0.0f;
	float height = 0.0f;
};

// Orientation и Motion разделены намеренно. Orientation — самостоятельное
// состояние сущности: его читает рендер и меняет управление. Motion — только
// способность двигаться и скорость вдоль Orientation.
//
// Если хранить направление внутри Motion, рендер, требующий Motion, перестанет
// видеть сущность после RemoveComponent<Motion> — она пропадёт с экрана, хотя
// ориентация у неё осталась бы. Разделение также делает зависимости систем
// явными: рендеру нужен только Orientation, движению — Orientation и Motion.
struct Orientation
{
	Direction direction = Direction::Up;
};

// Скорость вдоль Orientation. Ноль — сущность стоит, но остаётся видимой.
struct Motion
{
	float speed = 0.0f;
};

// Маркер: сущность — танк. Нужен, чтобы не выводить тип по набору компонентов.
struct Tank
{
};

// Маркер: сущность — снаряд. Есть Position, Orientation, Motion, BoxCollider
// и Lifetime.
struct Projectile
{
};

// Маркер: сущность — стена. Есть только Position, Wall и BoxCollider:
// стена не двигается, не стреляет и не имеет времени жизни.
struct Wall
{
};

// Сколько секунд сущность ещё проживёт. По истечении система времени жизни удаляет её.
struct Lifetime
{
	float secondsRemaining = 0.0f;
};

} // namespace libtanks::game
