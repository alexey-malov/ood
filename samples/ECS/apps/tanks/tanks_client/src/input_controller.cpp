#include "input_controller.hpp"

#include <optional>

namespace libtanks::view
{

namespace
{
std::optional<game::Direction> ReadDirection()
{
	using game::Direction;
	using Key = sf::Keyboard::Key;

	if (sf::Keyboard::isKeyPressed(Key::Left))
	{
		return Direction::Left;
	}
	if (sf::Keyboard::isKeyPressed(Key::Right))
	{
		return Direction::Right;
	}
	if (sf::Keyboard::isKeyPressed(Key::Up))
	{
		return Direction::Up;
	}
	if (sf::Keyboard::isKeyPressed(Key::Down))
	{
		return Direction::Down;
	}

	return std::nullopt;
}
} // namespace

FrameInput InputController::Poll(sf::RenderWindow& window)
{
	FrameInput frame;

	while (auto event = window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			frame.closeRequested = true;
		}
		else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
		{
			if (key->code == sf::Keyboard::Key::Space)
			{
				frame.player.shoot = true;
			}
		}
	}

	if (!window.hasFocus())
	{
		// Клавиши читаются глобально: без фокуса не реагируем на ввод из другого окна.
		frame.player = {};
		return frame;
	}

	frame.player.movement = ReadDirection();
	return frame;
}

} // namespace libtanks::view
