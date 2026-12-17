#include "render_system.hpp"

#include <libtanks/components.hpp>
#include <libtanks/game_constants.hpp>
#include <libtanks/geometry.hpp>

#include <SFML/Graphics.hpp>

namespace libtanks::view
{

namespace
{
// Половина ширины основания снаряда; длина совпадает с kProjectileSize.
constexpr float kProjectileHalfWidth = game::kProjectileSize / 2.0f;

void DrawTank(sf::RenderTarget& target, const game::Position& position, const game::Orientation& orientation)
{
	sf::RectangleShape body({ game::kTankSize, game::kTankSize });
	body.setOrigin({ game::kTankSize / 2.0f, game::kTankSize / 2.0f });
	body.setPosition({ position.x, position.y });
	body.setFillColor(sf::Color(200, 200, 200));
	target.draw(body);

	const auto direction = game::DirectionVector(orientation.direction);

	sf::VertexArray gun(sf::PrimitiveType::Lines, 2);
	gun[0].position = { position.x, position.y };
	gun[0].color = sf::Color::Red;
	gun[1].position = { position.x + direction.x * game::kMuzzleDistance, position.y + direction.y * game::kMuzzleDistance };
	gun[1].color = sf::Color::Red;
	target.draw(gun);
}

void DrawProjectile(sf::RenderTarget& target, const game::Position& position, const game::Orientation& orientation)
{
	const auto direction = game::DirectionVector(orientation.direction);
	const game::Vector2 perpendicular{ -direction.y, direction.x };

	sf::ConvexShape triangle(3);
	triangle.setPoint(0, { position.x + direction.x * game::kProjectileSize, position.y + direction.y * game::kProjectileSize });
	triangle.setPoint(1, { position.x - direction.x * kProjectileHalfWidth + perpendicular.x * kProjectileHalfWidth, position.y - direction.y * kProjectileHalfWidth + perpendicular.y * kProjectileHalfWidth });
	triangle.setPoint(2, { position.x - direction.x * kProjectileHalfWidth - perpendicular.x * kProjectileHalfWidth, position.y - direction.y * kProjectileHalfWidth - perpendicular.y * kProjectileHalfWidth });
	triangle.setFillColor(sf::Color::Yellow);
	target.draw(triangle);
}

void DrawWall(sf::RenderTarget& target, const game::Position& position)
{
	sf::RectangleShape body({ game::kWallSize, game::kWallSize });
	body.setOrigin({ game::kWallSize / 2.0f, game::kWallSize / 2.0f });
	body.setPosition({ position.x, position.y });
	body.setFillColor(sf::Color::Red);
	target.draw(body);
}
} // namespace

void RenderSystem(const ecs::Registry& registry, sf::RenderTarget& target)
{
	registry.Each<game::Wall, game::Position>(
		[&target](ecs::Entity, const game::Wall&, const game::Position& position) { DrawWall(target, position); });

	registry.Each<game::Tank, game::Position, game::Orientation>(
		[&target](ecs::Entity, const game::Tank&, const game::Position& position, const game::Orientation& orientation) {
			DrawTank(target, position, orientation);
		});

	registry.Each<game::Projectile, game::Position, game::Orientation>(
		[&target](ecs::Entity, const game::Projectile&, const game::Position& position, const game::Orientation& orientation) {
			DrawProjectile(target, position, orientation);
		});
}

} // namespace libtanks::view
