#pragma once
#include <memory>
#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "../core/Scene.hpp"
#include "Level.hpp"
#include "Projectile.hpp"
#include "Timer.hpp"
#include "Turret.hpp"
#include "Unit.hpp"

namespace gep::renderer { class renderer_2d; }

namespace td
{
	// The game (the tutorial's Game class). It owns the Scene, the Level and the lists of
	// units, turrets and projectiles, and runs the rounds: wait, spawn the wave's units
	// one after another, wait until they are all gone, next round.
	class TowerDefenseGame
	{
	public:
		TowerDefenseGame();

		// mouseWorld: the mouse cursor in world coordinates.
		void Update(float dT, glm::vec2 mouseWorld);
		void Draw(const gep::renderer::renderer_2d& renderer) const;

		// Used by the components.
		const Level& GetLevel() const { return level; }
		const std::vector<Unit*>& GetUnits() const { return listUnits; }
		bool IsUnitActive(const Unit* unit) const;
		void AddProjectile(glm::vec2 pos, glm::vec2 directionNormal, int damage);

	private:
		enum class State { Playing, Victory, Defeat };

		struct Wave
		{
			int soldierCount;
			int tankCount;
			float spawnInterval; // seconds between two units
		};
		static const std::vector<Wave> Waves;

		static constexpr int StartingGold = 120;
		static constexpr int StartingLives = 15;
		static constexpr float TimeBetweenRounds = 8.f;

		std::unique_ptr<Scene> scene;
		Level level;
		std::vector<Unit*> listUnits;
		std::vector<Turret*> listTurrets;
		std::vector<Projectile*> listProjectiles;

		State state = State::Playing;
		int gold = 0;
		int lives = 0;
		int waveCount = 0;           // waves started so far
		int soldiersToSpawn = 0;
		int tanksToSpawn = 0;
		Timer spawnTimer{ 1.f };
		Timer roundTimer{ TimeBetweenRounds };

		const TurretType* turretSelected = &TurretGun;
		glm::ivec2 mouseTile{ -1, -1 };
		bool overlayVisible = true;
		std::string message;
		Timer messageTimer{ 2.f };

		void NewGame();
		void ProcessInput(glm::vec2 mouseWorld);
		void UpdateUnits();
		void UpdateProjectiles();
		void UpdateSpawnUnitsIfRequired(float dT);
		void AddUnit(const UnitType& type);
		void AddTurret(glm::ivec2 tile);
		void RemoveTurretAt(glm::ivec2 tile);
		void ShowMessage(const std::string& text);
		void DrawHud(const gep::renderer::renderer_2d& renderer, const Camera& camera) const;
	};
}
