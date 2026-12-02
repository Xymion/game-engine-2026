#pragma once

// Draw order of the game's sprites (SpriteRenderer layer values; lower = further back).
namespace td::Layer
{
	constexpr int Ground = 0;
	constexpr int GroundDetail = 1;
	constexpr int Decoration = 5;
	constexpr int TowerBase = 10;
	constexpr int TowerBody = 11;
	constexpr int TowerBarrel = 12;
	constexpr int TowerCap = 13;
	constexpr int EnemyShadow = 19;
	constexpr int Enemy = 20;
	constexpr int HealthBar = 30;
	constexpr int Projectile = 40;
	constexpr int Effect = 50;
	constexpr int FloatingText = 60;
}
