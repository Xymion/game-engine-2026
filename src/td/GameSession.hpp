#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include <glm/glm.hpp>
#include "Definitions.hpp"
#include "Level.hpp"
#include "WaveManager.hpp"

class Scene;
class GameObject;
namespace gep::renderer { class renderer_2d; }

namespace td
{
	class Enemy;
	class Tower;

	// One play-through of the level. Owns the Scene with all game objects and the
	// consistent gameplay state: gold, lives, active enemies, towers, waves and the
	// win/lose outcome. Restarting the game = creating a new GameSession.
	class GameSession
	{
	public:
		enum class State { Playing, Victory, Defeat };

		enum class BuildResult { Ok, OutOfBounds, OnRoute, Blocked, Occupied, NotEnoughGold, GameOver };

		GameSession();
		~GameSession();
		GameSession(const GameSession&) = delete;
		GameSession& operator=(const GameSession&) = delete;

		void Update(float deltaTime);
		void Draw(const gep::renderer::renderer_2d& renderer) const;

		auto& GetScene() { return *scene; }
		auto& GetScene() const { return *scene; }
		auto& GetLevel() const { return level; }
		auto& GetWaves() { return waves; }
		auto& GetWaves() const { return waves; }
		auto GetState() const { return state; }

		// Economy -------------------------------------------------------------
		auto GetGold() const { return gold; }
		auto CanAfford(int cost) const { return gold >= cost; }
		auto GetLives() const { return lives; }
		auto GetKills() const { return kills; }

		// Construction --------------------------------------------------------
		auto CheckBuild(TowerType type, TileCoord tile) const -> BuildResult;
		auto BuildTower(TowerType type, TileCoord tile) -> BuildResult;
		auto GetTowerAt(TileCoord tile) const -> Tower*;
		// Removes the tower and refunds part of its cost. Returns the refund (0 if no tower).
		auto SellTower(TileCoord tile) -> int;
		static auto DescribeBuildResult(BuildResult result) -> const char*;

		// Enemies (used by components) ----------------------------------------
		void RegisterEnemy(Enemy* enemy);
		void UnregisterEnemy(Enemy* enemy);
		auto& GetEnemies() const { return enemies; }
		auto FindEnemy(std::uint32_t id) const -> Enemy*;
		auto ActiveEnemyCount() const -> int;
		void OnEnemyKilled(Enemy& enemy);
		void OnEnemyReachedBase(Enemy& enemy);

		// Combat (used by components) -----------------------------------------
		void SpawnProjectile(TowerType source, glm::vec2 from, const Enemy& target);
		void ResolveHit(TowerType source, glm::vec2 impact, std::uint32_t targetId);

		// Short announcement shown by the HUD (wave started/cleared...).
		auto& GetAnnouncement() const { return announcement; }
		auto GetAnnouncementTime() const { return announcementTimer; }

	private:
		Level level;
		int gold = StartingGold;
		int lives = StartingLives;
		int kills = 0;
		State state = State::Playing;
		std::uint32_t nextEnemyId = 1;
		std::vector<Enemy*> enemies;                       // non-owning; the Scene owns the objects
		std::unordered_map<int, GameObject*> towerObjects; // key: tile index
		WaveManager waves;
		std::string announcement;
		float announcementTimer = 0.f;
		int lastAnnouncedWave = 0;

		// Declared last: destroyed first, so components can still unregister themselves.
		std::unique_ptr<Scene> scene;

		void SpawnEnemy(EnemyType type, float healthMultiplier);
		void Announce(std::string text, float seconds = 2.5f);
		void SpawnBurst(glm::vec2 position, glm::vec4 color, int count, float speed, float size, float lifetime);
		void SpawnRing(glm::vec2 position, glm::vec4 color, float startSize, float endSize, float lifetime);
		void SpawnText(glm::vec2 position, std::string text, glm::vec4 color);
		static auto TileKey(TileCoord tile) { return tile.row * Level::Columns + tile.col; }
	};
}
