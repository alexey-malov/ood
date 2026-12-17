#pragma once

#include <libtanks/player_input.hpp>

#include <SFML/Graphics.hpp>

namespace libtanks::view
{

struct FrameInput
{
	game::PlayerInput player;
	bool closeRequested = false;
};

// Единственный потребитель событий окна: переводит SFML в намерения игрока.
class InputController
{
public:
	FrameInput Poll(sf::RenderWindow& window);
};

} // namespace libtanks::view
