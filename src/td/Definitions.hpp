#pragma once
#include <array>
#include <cstddef>
#include <vector>
#include <glm/glm.hpp>

// Data-driven gameplay definitions. Enemy and tower *behaviour* is shared code
// (Enemy / Tower components); the types below only differ in these values.
namespace td
{
	// ---------------------------------------------------------------- Enemies
	enum class EnemyType { Grunt, Runner, Brute, Count };

	enum class EnemyShape { Square, Diamond, Face };

	struct EnemyDef
	{
		const char* name;
		float maxHealth;
		float speed;        // world units (pixels) per second
		int reward;         // gold for killing it
		int livesCost;      // lives lost when it reaches the base
		float size;         // sprite size in world units
		glm::vec4 color;
		EnemyShape shape;
	};

	inline const EnemyDef& GetEnemyDef(EnemyType type)
	{
		static const std::array<EnemyDef, static_cast<std::size_t>(EnemyType::Count)> defs = { {
			{ "Grunt",  70.f,  70.f,  6, 1, 34.f, { 0.86f, 0.27f, 0.24f, 1.f }, EnemyShape::Square },
			{ "Runner", 40.f, 135.f,  5, 1, 28.f, { 0.98f, 0.80f, 0.20f, 1.f }, EnemyShape::Diamond },
			{ "Brute", 320.f,  42.f, 20, 3, 50.f, { 0.78f, 0.55f, 1.00f, 1.f }, EnemyShape::Face },
		} };
		return defs[static_cast<std::size_t>(type)];
	}

	// ----------------------------------------------------------------- Towers
	enum class TowerType { Archer, Cannon, Frost, Count };

	struct TowerDef
	{
		const char* name;
		int cost;
		float damage;          // per hit
		float range;           // world units
		float cooldown;        // seconds between shots
		float projectileSpeed; // world units per second
		float splashRadius;    // 0 = single target
		float slowFactor;      // speed multiplier applied on hit (1 = no slow)
		float slowDuration;    // seconds
		glm::vec4 color;       // body color
		glm::vec4 projectileColor;
		const char* description;
	};

	inline const TowerDef& GetTowerDef(TowerType type)
	{
		static const std::array<TowerDef, static_cast<std::size_t>(TowerType::Count)> defs = { {
			{ "Archer", 50, 16.f, 160.f, 0.5f, 650.f,  0.f, 1.0f, 0.f,
				{ 0.35f, 0.65f, 0.30f, 1.f }, { 0.95f, 0.90f, 0.70f, 1.f }, "FAST SINGLE TARGET" },
			{ "Cannon", 110, 45.f, 135.f, 1.6f, 380.f, 65.f, 1.0f, 0.f,
				{ 0.45f, 0.45f, 0.52f, 1.f }, { 0.15f, 0.15f, 0.18f, 1.f }, "SLOW, SPLASH DAMAGE" },
			{ "Frost", 75, 7.f, 125.f, 0.9f, 500.f, 45.f, 0.45f, 2.0f,
				{ 0.40f, 0.75f, 0.95f, 1.f }, { 0.75f, 0.95f, 1.00f, 1.f }, "SLOWS ENEMIES" },
		} };
		return defs[static_cast<std::size_t>(type)];
	}

	constexpr float SellRefundRatio = 0.6f;

	// ------------------------------------------------------------------ Waves
	struct SpawnGroup
	{
		EnemyType type;
		int count;
		float interval;     // seconds between spawns inside the group
		float delayBefore;  // pause before the group starts
	};

	struct WaveDef
	{
		std::vector<SpawnGroup> groups;
		float healthMultiplier = 1.f;
		int clearBonus = 0; // gold awarded when the wave is cleared
	};

	inline const std::vector<WaveDef>& GetWaves()
	{
		static const std::vector<WaveDef> waves = {
			{ { { EnemyType::Grunt, 8, 1.1f, 0.f } }, 1.0f, 20 },
			{ { { EnemyType::Grunt, 6, 0.9f, 0.f }, { EnemyType::Runner, 6, 0.6f, 1.5f } }, 1.0f, 25 },
			{ { { EnemyType::Runner, 12, 0.45f, 0.f }, { EnemyType::Grunt, 6, 0.8f, 1.5f } }, 1.15f, 30 },
			{ { { EnemyType::Brute, 2, 3.0f, 0.f }, { EnemyType::Grunt, 10, 0.7f, 2.0f } }, 1.35f, 35 },
			{ { { EnemyType::Runner, 16, 0.35f, 0.f }, { EnemyType::Brute, 4, 2.2f, 1.5f } }, 1.6f, 40 },
			{ { { EnemyType::Grunt, 12, 0.5f, 0.f }, { EnemyType::Runner, 12, 0.35f, 1.f }, { EnemyType::Brute, 6, 1.6f, 1.f } }, 1.9f, 0 },
		};
		return waves;
	}

	// ------------------------------------------------------------ Game rules
	constexpr int StartingGold = 160;
	constexpr int StartingLives = 20;
	constexpr float FirstWaveDelay = 15.f;  // seconds to build before wave 1 (SPACE skips)
	constexpr float BetweenWaveDelay = 8.f; // seconds between waves (SPACE skips)
}
