#pragma once
#include <vector>
#include <glm/glm.hpp>

// Gameplay data. Enemy and tower types share the same code (Enemy / Tower components);
// a type is just one of the rows below.
namespace td
{
	// ---------------------------------------------------------------- Enemies
	enum class EnemyType { Grunt, Brute };

	struct EnemyDef
	{
		const char* name;
		float maxHealth;
		float speed;       // world units (pixels) per second
		int reward;        // gold for killing it
		int livesCost;     // lives lost when it reaches the base
		float size;        // sprite size in world units
		glm::vec4 color;
		const char* texture; // nullptr = plain colored square
	};

	inline const EnemyDef& GetEnemyDef(EnemyType type)
	{
		static const EnemyDef grunt{ "GRUNT", 60.f, 75.f, 5, 1, 34.f, { 0.85f, 0.25f, 0.2f, 1.f }, nullptr };
		static const EnemyDef brute{ "BRUTE", 260.f, 40.f, 20, 3, 50.f, { 0.8f, 0.6f, 1.f, 1.f }, "assets/awesomeface.png" };
		return type == EnemyType::Grunt ? grunt : brute;
	}

	// ----------------------------------------------------------------- Towers
	enum class TowerType { Archer, Cannon };
	constexpr int TowerTypeCount = 2;

	struct TowerDef
	{
		const char* name;
		int cost;
		float damage;   // per shot
		float range;    // world units
		float cooldown; // seconds between shots
		glm::vec4 color;
	};

	inline const TowerDef& GetTowerDef(TowerType type)
	{
		static const TowerDef archer{ "ARCHER", 50, 12.f, 150.f, 0.4f, { 0.3f, 0.7f, 0.3f, 1.f } };
		static const TowerDef cannon{ "CANNON", 100, 50.f, 190.f, 1.5f, { 0.35f, 0.35f, 0.45f, 1.f } };
		return type == TowerType::Archer ? archer : cannon;
	}

	// ------------------------------------------------------------------ Waves
	// A wave is a list of groups; the groups spawn one after another.
	struct SpawnGroup
	{
		EnemyType type;
		int count;
		float interval; // seconds between two spawns
	};

	using WaveDef = std::vector<SpawnGroup>;

	inline const std::vector<WaveDef>& GetWaveDefs()
	{
		static const std::vector<WaveDef> waves = {
			{ { EnemyType::Grunt, 8, 1.0f } },
			{ { EnemyType::Grunt, 12, 0.8f } },
			{ { EnemyType::Grunt, 10, 0.7f }, { EnemyType::Brute, 2, 3.0f } },
			{ { EnemyType::Grunt, 16, 0.5f }, { EnemyType::Brute, 4, 2.0f } },
			{ { EnemyType::Brute, 6, 2.0f }, { EnemyType::Grunt, 20, 0.4f } },
		};
		return waves;
	}

	// ------------------------------------------------------------ Game rules
	constexpr int StartingGold = 150;
	constexpr int StartingLives = 20;

	// Draw order (SpriteRenderer layers): lower values are drawn first.
	namespace Layer
	{
		constexpr int Ground = 0;
		constexpr int Road = 1;
		constexpr int Building = 5;
		constexpr int Tower = 10;
		constexpr int Enemy = 20;
		constexpr int HealthBar = 30;
		constexpr int Effect = 40;
	}
}
