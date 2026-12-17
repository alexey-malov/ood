#include "input_controller.hpp"
#include "render_system.hpp"

#include <libtanks/game.hpp>

#include <SFML/Graphics.hpp>

int main()
{
	sf::RenderWindow window(sf::VideoMode({ 800, 600 }), "Tanks");
	window.setFramerateLimit(60);
	window.setKeyRepeatEnabled(false);

	libtanks::game::World world;
	libtanks::view::InputController inputController;
	const auto tank = world.CreateTank({ 400.0f, 300.0f });
	world.CreateWall({ 200.0f, 200.0f });
	world.CreateWall({ 600.0f, 400.0f });

	sf::Clock clock;

	while (window.isOpen())
	{
		const auto frame = inputController.Poll(window);
		if (frame.closeRequested)
		{
			window.close();
			break;
		}

		world.SetPlayerInput(tank, frame.player);
		world.Update(clock.restart().asSeconds());

		window.clear(sf::Color::Black);
		libtanks::view::RenderSystem(world.GetRegistry(), window);
		window.display();
	}

	return 0;
}
