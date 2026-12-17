#pragma once

namespace libtanks::game
{

// Скорость танка по умолчанию, px/s.
inline constexpr float kTankSpeed = 200.0f;

// Размер танка и его прямоугольника столкновения, px.
inline constexpr float kTankSize = 40.0f;

// Размер стены — как у танка.
inline constexpr float kWallSize = kTankSize;

// Скорость снаряда, px/s.
inline constexpr float kProjectileSpeed = 400.0f;

// Размер квадратного коллайдера снаряда, px. Совпадает с длиной отрисовки.
inline constexpr float kProjectileSize = 10.0f;

// Время жизни снаряда, s. При 400 px/s это ~800 px пути.
inline constexpr float kProjectileLifetime = 2.0f;

// Расстояние от центра танка до точки появления снаряда, px.
inline constexpr float kMuzzleDistance = 30.0f;

} // namespace libtanks::game
