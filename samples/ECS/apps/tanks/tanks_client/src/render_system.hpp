#pragma once

#include "ecs.hpp"

#include <SFML/Graphics.hpp>

namespace libtanks::view
{

// Рисует сущности по их компонентам. Реестр только для чтения:
// система не меняет мир и не создаёт сущности.
void RenderSystem(const ecs::Registry& registry, sf::RenderTarget& target);

} // namespace libtanks::view
