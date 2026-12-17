#pragma once

namespace libtanks::game
{

// Направление/смещение. Отдельный тип от Position,
// чтобы точка и вектор не путались.
struct Vector2
{
	float x = 0.0f;
	float y = 0.0f;
};

// Направление движения в экранных координатах.
enum class Direction
{
	Up,
	Down,
	Left,
	Right,
};

// Единичный вектор направления в экранных координатах (ось Y направлена вниз).
constexpr Vector2 DirectionVector(Direction direction) noexcept
{
	switch (direction)
	{
	case Direction::Up:
		return { 0.0f, -1.0f };
	case Direction::Down:
		return { 0.0f, 1.0f };
	case Direction::Left:
		return { -1.0f, 0.0f };
	case Direction::Right:
		return { 1.0f, 0.0f };
	}

	return {};
}

} // namespace libtanks::game
