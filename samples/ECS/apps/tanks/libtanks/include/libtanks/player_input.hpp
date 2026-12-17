#pragma once

#include "libtanks/geometry.hpp"

#include <optional>

namespace libtanks::game
{

// Намерения игрока. Это компонент: его наличие делает сущность управляемой,
// поэтому в мире может быть несколько игроков или ботов с одним набором систем.
struct PlayerInput
{
	// Направление, пока клавиша зажата; nullopt — игрок не двигается.
	std::optional<Direction> movement;

	// Запрос выстрела. World гасит флаг в том же Update: это команда на один
	// кадр, а не длительное состояние.
	bool shoot = false;
};

} // namespace libtanks::game
