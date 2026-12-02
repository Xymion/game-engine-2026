#pragma once
#include <cstddef>
#include <functional>
#include <vector>
#include "Definitions.hpp"

namespace td
{
	// Drives wave progression independently of how enemies look or behave:
	// it only asks a spawn callback to create enemies and an "alive" callback how
	// many enemies are still active.
	//
	// Countdown -> Spawning (groups over time) -> Clearing (wait until no enemy is
	// active) -> Countdown for the next wave ... -> Completed.
	class WaveManager
	{
	public:
		enum class Phase { Countdown, Spawning, Clearing, Completed };

		using SpawnFn = std::function<void(EnemyType type, float healthMultiplier)>;
		using AliveFn = std::function<int()>;
		using WaveClearedFn = std::function<void(int waveNumber, int bonus)>;

		WaveManager(const std::vector<WaveDef>& waves, SpawnFn spawn, AliveFn alive, WaveClearedFn onCleared);

		void Update(float deltaTime);
		// Skips the remaining countdown and starts the next wave right away.
		void StartNextWaveNow();

		auto GetPhase() const { return phase; }
		auto GetCountdown() const { return countdown; }
		auto GetTotalWaves() const { return static_cast<int>(waves.size()); }
		// 1-based number of the current wave (or of the upcoming one during a countdown).
		auto GetWaveNumber() const { return static_cast<int>(waveIndex) + 1; }
		auto GetCompletedWaves() const { return completedWaves; }
		auto GetRemainingToSpawn() const { return remainingToSpawn; }
		auto IsCompleted() const { return phase == Phase::Completed; }

	private:
		const std::vector<WaveDef>& waves;
		SpawnFn spawn;
		AliveFn alive;
		WaveClearedFn onCleared;

		Phase phase = Phase::Countdown;
		std::size_t waveIndex = 0;
		std::size_t groupIndex = 0;
		int spawnedInGroup = 0;
		int remainingToSpawn = 0;
		int completedWaves = 0;
		float countdown = 0.f;
		float spawnTimer = 0.f;

		void BeginWave();
	};
}
