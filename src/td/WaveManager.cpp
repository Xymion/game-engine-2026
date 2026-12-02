#include "WaveManager.hpp"
#include <SDL3/SDL_log.h>

namespace td
{
	WaveManager::WaveManager(const std::vector<WaveDef>& waves, SpawnFn spawn, AliveFn alive, WaveClearedFn onCleared)
		: waves(waves), spawn(std::move(spawn)), alive(std::move(alive)), onCleared(std::move(onCleared)),
		countdown(FirstWaveDelay)
	{
		if (waves.empty()) phase = Phase::Completed;
	}

	void WaveManager::StartNextWaveNow()
	{
		if (phase == Phase::Countdown)
		{
			countdown = 0.f;
		}
	}

	void WaveManager::BeginWave()
	{
		const auto& wave = waves[waveIndex];
		phase = Phase::Spawning;
		groupIndex = 0;
		spawnedInGroup = 0;
		remainingToSpawn = 0;
		for (const auto& group : wave.groups) remainingToSpawn += group.count;
		spawnTimer = wave.groups.empty() ? 0.f : wave.groups.front().delayBefore;
		SDL_Log("Wave %d/%zu started (%d enemies)", GetWaveNumber(), waves.size(), remainingToSpawn);
	}

	void WaveManager::Update(float deltaTime)
	{
		switch (phase)
		{
		case Phase::Countdown:
			countdown -= deltaTime;
			if (countdown <= 0.f)
			{
				countdown = 0.f;
				BeginWave();
			}
			break;

		case Phase::Spawning:
		{
			const auto& wave = waves[waveIndex];
			spawnTimer -= deltaTime;
			// A loop (not an if) so that long frames never lose spawns.
			while (spawnTimer <= 0.f && groupIndex < wave.groups.size())
			{
				const auto& group = wave.groups[groupIndex];
				spawn(group.type, wave.healthMultiplier);
				++spawnedInGroup;
				--remainingToSpawn;

				if (spawnedInGroup >= group.count)
				{
					++groupIndex;
					spawnedInGroup = 0;
					if (groupIndex < wave.groups.size())
						spawnTimer += group.interval + wave.groups[groupIndex].delayBefore;
				}
				else
				{
					spawnTimer += group.interval;
				}
			}
			if (groupIndex >= wave.groups.size())
			{
				phase = Phase::Clearing;
			}
			break;
		}

		case Phase::Clearing:
			if (alive() == 0)
			{
				++completedWaves;
				const int bonus = waves[waveIndex].clearBonus;
				if (onCleared) onCleared(GetWaveNumber(), bonus);

				if (waveIndex + 1 >= waves.size())
				{
					phase = Phase::Completed;
				}
				else
				{
					++waveIndex;
					phase = Phase::Countdown;
					countdown = BetweenWaveDelay;
				}
			}
			break;

		case Phase::Completed:
			break;
		}
	}
}
