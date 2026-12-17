#pragma once

#include "libtanks/components.hpp"

#include <cmath>

namespace libtanks::game
{

// true, если прямоугольники пересекаются. Касание границами не считается пересечением.
inline bool Overlaps(const Position& aPosition, const BoxCollider& a, const Position& bPosition, const BoxCollider& b) noexcept
{
	const auto halfWidthSum = (a.width + b.width) * 0.5f;
	const auto halfHeightSum = (a.height + b.height) * 0.5f;

	return std::abs(aPosition.x - bPosition.x) < halfWidthSum && std::abs(aPosition.y - bPosition.y) < halfHeightSum;
}

} // namespace libtanks::game
