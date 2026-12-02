#include "GameSession.hpp"
#include <algorithm>
#include <cmath>
#include <SDL3/SDL_log.h>
#include "../core/Scene.hpp"
#include "../core/ResourceManager.hpp"
#include "../Renderer/Renderer_2d.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "Components.hpp"
#include "Effects.hpp"
#include "Layers.hpp"

namespace td
{
	namespace
	{
		constexpr const char* FaceTexture = "assets/awesomeface.png";
	}

	GameSession::GameSession()
		: waves(td::GetWaves(),
			[this](EnemyType type, float hp) { SpawnEnemy(type, hp); },
			[this]() { return ActiveEnemyCount(); },
			[this](int wave, int bonus)
			{
				gold += bonus;
				if (wave < waves.GetTotalWaves())
					Announce("WAVE " + std::to_string(wave) + " CLEARED!" + (bonus > 0 ? "  +" + std::to_string(bonus) + " GOLD" : ""));
			}),
		scene(std::make_unique<Scene>("TowerDefense"))
	{
		scene->GetCamera().SetResolution({ 1280.f, 720.f });
		scene->GetCamera().SetPosition({ 0.f, 0.f });
		level.BuildVisuals(*scene);
		Announce("BUILD TOWERS, THEN PRESS SPACE TO START", 4.f);
	}

	GameSession::~GameSession()
	{
		// Destroy all objects while the rest of the session (enemy registry) is still valid.
		scene.reset();
	}

	void GameSession::Update(float deltaTime)
	{
		announcementTimer = std::max(0.f, announcementTimer - deltaTime);

		if (state != State::Playing)
		{
			return; // the world is frozen once the game has ended
		}

		waves.Update(deltaTime);
		if (waves.GetPhase() == WaveManager::Phase::Spawning && waves.GetWaveNumber() != lastAnnouncedWave)
		{
			lastAnnouncedWave = waves.GetWaveNumber();
			Announce("WAVE " + std::to_string(lastAnnouncedWave) + " INCOMING!", 2.f);
		}

		scene->Update(deltaTime);

		// Win / lose checks happen after the scene update so every death and every
		// enemy reaching the base in this frame has already been accounted for.
		if (lives <= 0)
		{
			lives = 0;
			state = State::Defeat;
			SDL_Log("Defeat on wave %d", waves.GetWaveNumber());
		}
		else if (waves.IsCompleted() && ActiveEnemyCount() == 0)
		{
			state = State::Victory;
			SDL_Log("Victory! lives=%d gold=%d kills=%d", lives, gold, kills);
		}
	}

	void GameSession::Draw(const gep::renderer::renderer_2d& renderer) const
	{
		scene->Draw(renderer);
	}

	// ------------------------------------------------------------ Construction
	auto GameSession::CheckBuild(TowerType type, TileCoord tile) const -> BuildResult
	{
		if (state != State::Playing) return BuildResult::GameOver;
		if (!level.IsInside(tile)) return BuildResult::OutOfBounds;
		switch (level.GetTile(tile))
		{
		case TileType::Path:
		case TileType::Spawn:
		case TileType::Base: return BuildResult::OnRoute;
		case TileType::Blocked: return BuildResult::Blocked;
		case TileType::Grass: break;
		}
		if (level.IsOccupied(tile)) return BuildResult::Occupied;
		if (!CanAfford(GetTowerDef(type).cost)) return BuildResult::NotEnoughGold;
		return BuildResult::Ok;
	}

	auto GameSession::DescribeBuildResult(BuildResult result) -> const char*
	{
		switch (result)
		{
		case BuildResult::Ok: return "OK";
		case BuildResult::OutOfBounds: return "OUTSIDE THE MAP";
		case BuildResult::OnRoute: return "CAN'T BUILD ON THE ENEMY ROUTE";
		case BuildResult::Blocked: return "THIS TILE IS BLOCKED";
		case BuildResult::Occupied: return "A TOWER IS ALREADY HERE";
		case BuildResult::NotEnoughGold: return "NOT ENOUGH GOLD";
		case BuildResult::GameOver: return "THE GAME IS OVER";
		}
		return "";
	}

	auto GameSession::BuildTower(TowerType type, TileCoord tile) -> BuildResult
	{
		const BuildResult check = CheckBuild(type, tile);
		if (check != BuildResult::Ok) return check;

		const TowerDef& def = GetTowerDef(type);
		gold -= def.cost;
		level.SetOccupied(tile, true);

		auto* object = scene->CreateGameObject(std::string("Tower_") + def.name);
		const glm::vec2 center = level.TileCenter(tile);
		object->GetTransform().Position = glm::vec3(center, 0.f);

		object->AddComponent<SpriteRenderer>(glm::vec4(0.25f, 0.24f, 0.23f, 1.f), glm::vec2(54.f), Layer::TowerBase);
		object->AddComponent<SpriteRenderer>(def.color * glm::vec4(0.75f, 0.75f, 0.75f, 1.f), glm::vec2(44.f), Layer::TowerBody)->SetLocalRotation(0.785f);
		object->AddComponent<SpriteRenderer>(def.color, glm::vec2(32.f), Layer::TowerBody);
		const float barrelWidth = type == TowerType::Cannon ? 14.f : 8.f;
		auto* barrel = object->AddComponent<SpriteRenderer>(glm::vec4(0.18f, 0.17f, 0.17f, 1.f), glm::vec2(30.f, barrelWidth), Layer::TowerBarrel);
		object->AddComponent<SpriteRenderer>(def.color * 1.25f, glm::vec2(14.f), Layer::TowerCap)->SetLocalRotation(0.785f);
		object->AddComponent<Tower>(*this, type, tile, barrel);

		towerObjects[TileKey(tile)] = object;
		SpawnRing(center, glm::vec4(1.f, 1.f, 1.f, 0.6f), 30.f, 80.f, 0.35f);
		SpawnText(center + glm::vec2(0.f, 30.f), "-" + std::to_string(def.cost), { 1.f, 0.85f, 0.3f, 1.f });
		return BuildResult::Ok;
	}

	auto GameSession::GetTowerAt(TileCoord tile) const -> Tower*
	{
		auto it = towerObjects.find(TileKey(tile));
		return it == towerObjects.end() ? nullptr : it->second->GetComponent<Tower>();
	}

	auto GameSession::SellTower(TileCoord tile) -> int
	{
		if (state != State::Playing) return 0;
		auto it = towerObjects.find(TileKey(tile));
		if (it == towerObjects.end()) return 0;

		const int refund = it->second->GetComponent<Tower>()->GetSellValue();
		gold += refund;
		scene->RemoveGameObject(it->second);
		towerObjects.erase(it);
		level.SetOccupied(tile, false);

		const glm::vec2 center = level.TileCenter(tile);
		SpawnBurst(center, { 0.6f, 0.6f, 0.6f, 1.f }, 8, 120.f, 10.f, 0.4f);
		SpawnText(center + glm::vec2(0.f, 30.f), "+" + std::to_string(refund), { 1.f, 0.85f, 0.3f, 1.f });
		return refund;
	}

	// ---------------------------------------------------------------- Enemies
	void GameSession::SpawnEnemy(EnemyType type, float healthMultiplier)
	{
		const EnemyDef& def = GetEnemyDef(type);
		auto* object = scene->CreateGameObject(std::string("Enemy_") + def.name);

		// Shadow (slightly offset, darker) and body.
		auto* shadow = object->AddComponent<SpriteRenderer>(glm::vec4(0.f, 0.f, 0.f, 0.3f), glm::vec2(def.size), Layer::EnemyShadow);
		shadow->SetLocalOffset({ 3.f, -4.f });
		auto* body = object->AddComponent<SpriteRenderer>(def.color, glm::vec2(def.size), Layer::Enemy);
		switch (def.shape)
		{
		case EnemyShape::Square:
			// Darker outline under the body.
			object->AddComponent<SpriteRenderer>(def.color * glm::vec4(0.45f, 0.45f, 0.45f, 1.f), glm::vec2(def.size + 6.f), Layer::Enemy - 1);
			break;
		case EnemyShape::Diamond:
			body->SetLocalRotation(0.785f);
			shadow->SetLocalRotation(0.785f);
			object->AddComponent<Spinner>(5.f);
			break;
		case EnemyShape::Face:
			// Textured enemy: the face texture is shared through the ResourceManager.
			body->SetTexture(FaceTexture);
			shadow->SetVisible(false);
			break;
		}

		object->AddComponent<Health>(def.maxHealth * healthMultiplier);
		object->AddComponent<PathFollower>(level.GetWaypoints(), def.speed);
		object->AddComponent<HealthBar>(def.size, def.size * 0.5f + 8.f);
		object->AddComponent<Enemy>(*this, type, nextEnemyId++);
	}

	void GameSession::RegisterEnemy(Enemy* enemy)
	{
		enemies.push_back(enemy);
	}

	void GameSession::UnregisterEnemy(Enemy* enemy)
	{
		std::erase(enemies, enemy);
	}

	auto GameSession::FindEnemy(std::uint32_t id) const -> Enemy*
	{
		for (auto* enemy : enemies)
		{
			if (enemy->GetId() == id) return enemy;
		}
		return nullptr;
	}

	auto GameSession::ActiveEnemyCount() const -> int
	{
		return static_cast<int>(std::count_if(enemies.begin(), enemies.end(), [](const Enemy* e) { return e->IsActive(); }));
	}

	void GameSession::OnEnemyKilled(Enemy& enemy)
	{
		const EnemyDef& def = enemy.GetDef();
		gold += def.reward;
		++kills;
		SpawnBurst(enemy.GetPosition(), def.color, 8, 160.f, def.size * 0.3f, 0.45f);
		SpawnText(enemy.GetPosition() + glm::vec2(0.f, 20.f), "+" + std::to_string(def.reward), { 1.f, 0.85f, 0.3f, 1.f });
		scene->RemoveGameObject(enemy.GetOwner());
	}

	void GameSession::OnEnemyReachedBase(Enemy& enemy)
	{
		const EnemyDef& def = enemy.GetDef();
		lives -= def.livesCost;
		SpawnRing(level.GetBasePosition(), { 1.f, 0.2f, 0.2f, 0.9f }, 40.f, 120.f, 0.5f);
		SpawnText(level.GetBasePosition() + glm::vec2(0.f, 40.f), "-" + std::to_string(def.livesCost) + " LIFE", { 1.f, 0.3f, 0.3f, 1.f });
		scene->RemoveGameObject(enemy.GetOwner());
	}

	// ----------------------------------------------------------------- Combat
	void GameSession::SpawnProjectile(TowerType source, glm::vec2 from, const Enemy& target)
	{
		const TowerDef& def = GetTowerDef(source);
		auto* object = scene->CreateGameObject("Projectile");
		object->GetTransform().Position = glm::vec3(from, 0.f);

		switch (source)
		{
		case TowerType::Archer:
			object->AddComponent<SpriteRenderer>(def.projectileColor, glm::vec2(16.f, 3.f), Layer::Projectile);
			break;
		case TowerType::Cannon:
			object->AddComponent<SpriteRenderer>(def.projectileColor, glm::vec2(11.f), Layer::Projectile);
			SpawnRing(from, { 1.f, 0.9f, 0.6f, 0.8f }, 8.f, 26.f, 0.15f); // muzzle flash
			break;
		case TowerType::Frost:
			object->AddComponent<SpriteRenderer>(def.projectileColor, glm::vec2(10.f), Layer::Projectile)->SetLocalRotation(0.785f);
			break;
		default:
			break;
		}
		object->AddComponent<Projectile>(*this, source, target.GetId(), target.GetPosition());
	}

	void GameSession::ResolveHit(TowerType source, glm::vec2 impact, std::uint32_t targetId)
	{
		const TowerDef& def = GetTowerDef(source);

		auto hit = [&](Enemy& enemy)
		{
			enemy.ApplySlow(def.slowFactor, def.slowDuration);
			enemy.TakeDamage(def.damage);
		};

		if (def.splashRadius > 0.f)
		{
			const float radiusSq = def.splashRadius * def.splashRadius;
			// Copy: damage can kill enemies, but objects are only destroyed at frame end,
			// so the registry stays valid; the copy just keeps iteration simple.
			const auto targets = enemies;
			for (auto* enemy : targets)
			{
				if (!enemy->IsActive()) continue;
				const glm::vec2 d = enemy->GetPosition() - impact;
				if (glm::dot(d, d) <= radiusSq) hit(*enemy);
			}
			const glm::vec4 ringColor = source == TowerType::Frost ? glm::vec4(0.7f, 0.95f, 1.f, 0.8f) : glm::vec4(1.f, 0.6f, 0.2f, 0.9f);
			SpawnRing(impact, ringColor, 10.f, def.splashRadius * 2.f, 0.3f);
			if (source == TowerType::Cannon)
				SpawnBurst(impact, { 1.f, 0.75f, 0.3f, 1.f }, 6, 140.f, 7.f, 0.3f);
		}
		else if (Enemy* target = FindEnemy(targetId); target && target->IsActive())
		{
			hit(*target);
			SpawnBurst(impact, def.projectileColor, 3, 90.f, 4.f, 0.2f);
		}
	}

	// ---------------------------------------------------------------- Effects
	void GameSession::Announce(std::string text, float seconds)
	{
		announcement = std::move(text);
		announcementTimer = seconds;
	}

	void GameSession::SpawnBurst(glm::vec2 position, glm::vec4 color, int count, float speed, float size, float lifetime)
	{
		for (int i = 0; i < count; ++i)
		{
			const float angle = (i + 0.5f) * 6.2831853f / count + (nextEnemyId * 0.37f + i);
			auto* object = scene->CreateGameObject("Particle");
			object->GetTransform().Position = glm::vec3(position, 0.f);
			object->AddComponent<SpriteRenderer>(color, glm::vec2(size), Layer::Effect);
			Effect::Params params;
			params.lifetime = lifetime;
			params.velocity = glm::vec2(std::cos(angle), std::sin(angle)) * speed;
			params.startSize = size;
			params.endSize = size * 0.3f;
			params.spin = 6.f;
			params.drag = 3.f;
			object->AddComponent<Effect>(*scene, params);
		}
	}

	void GameSession::SpawnRing(glm::vec2 position, glm::vec4 color, float startSize, float endSize, float lifetime)
	{
		// A "ring" made of a rotated square outline would need 4 sprites; a fading,
		// growing diamond reads well enough as a shockwave.
		auto* object = scene->CreateGameObject("Ring");
		object->GetTransform().Position = glm::vec3(position, 0.f);
		object->AddComponent<SpriteRenderer>(glm::vec4(glm::vec3(color), color.a * 0.55f), glm::vec2(startSize), Layer::Effect)->SetLocalRotation(0.785f);
		Effect::Params params;
		params.lifetime = lifetime;
		params.startSize = startSize;
		params.endSize = endSize;
		object->AddComponent<Effect>(*scene, params);
	}

	void GameSession::SpawnText(glm::vec2 position, std::string text, glm::vec4 color)
	{
		auto* object = scene->CreateGameObject("FloatingText");
		object->GetTransform().Position = glm::vec3(position, 0.f);
		object->AddComponent<FloatingText>(*scene, std::move(text), color);
	}
}
