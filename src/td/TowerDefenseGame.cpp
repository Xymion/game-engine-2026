#include "TowerDefenseGame.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include "../core/InputSystem.hpp"
#include "../Renderer/BitmapFont.hpp"
#include "../Renderer/Renderer_2d.hpp"
#include "../Renderer/SpriteRenderer.hpp"

namespace td
{
	namespace font = gep::renderer::font;

	// The waves of the level: soldiers first, then tanks.
	const std::vector<TowerDefenseGame::Wave> TowerDefenseGame::Waves = {
		{ 10, 0, 0.8f },
		{ 16, 0, 0.55f },
		{ 16, 4, 0.45f },
		{ 24, 8, 0.35f },
		{ 30, 14, 0.3f },
	};

	TowerDefenseGame::TowerDefenseGame()
	{
		NewGame();
	}

	void TowerDefenseGame::NewGame()
	{
		// A new Scene destroys every object of the previous game.
		listUnits.clear();
		listTurrets.clear();
		listProjectiles.clear();
		scene = std::make_unique<Scene>("TowerDefense");
		scene->GetCamera().SetResolution({ 1280.f, 720.f });
		level = Level();
		level.CreateTileObjects(*scene);

		state = State::Playing;
		gold = StartingGold;
		lives = StartingLives;
		waveCount = 0;
		soldiersToSpawn = tanksToSpawn = 0;
		roundTimer.ResetToMax();
		message.clear();
	}

	void TowerDefenseGame::Update(float dT, glm::vec2 mouseWorld)
	{
		ProcessInput(mouseWorld);
		messageTimer.CountDown(dT);
		if (state != State::Playing) return;

		scene->Update(dT);           // units move, turrets aim and shoot, projectiles fly
		UpdateUnits();               // remove dead units and units that reached the target
		UpdateProjectiles();
		UpdateSpawnUnitsIfRequired(dT);

		if (lives <= 0)
			state = State::Defeat;
	}

	void TowerDefenseGame::ProcessInput(glm::vec2 mouseWorld)
	{
		const InputManager& input = InputManager::Instance();
		glm::vec2 tilePos = Level::WorldToTile(mouseWorld);
		mouseTile = { static_cast<int>(std::floor(tilePos.x)), static_cast<int>(std::floor(tilePos.y)) };

		if (input.IsKeyDown(SDLK_R)) NewGame();
		if (input.IsKeyDown(SDLK_H)) overlayVisible = !overlayVisible;
		if (state != State::Playing) return;

		// Select the turret type.
		if (input.IsKeyDown(SDLK_1)) turretSelected = &TurretGun;
		if (input.IsKeyDown(SDLK_2)) turretSelected = &TurretCannon;

		if (input.IsMouseDown(SDL_BUTTON_LEFT)) AddTurret(mouseTile);
		if (input.IsMouseDown(SDL_BUTTON_RIGHT)) RemoveTurretAt(mouseTile);
	}

	void TowerDefenseGame::UpdateUnits()
	{
		for (auto it = listUnits.begin(); it != listUnits.end();)
		{
			Unit* unit = *it;
			if (unit->IsAlive() && !unit->ReachedTarget())
			{
				++it;
				continue;
			}
			if (unit->IsAlive())
				lives = std::max(0, lives - unit->GetType().livesCost); // reached the target
			else
				gold += unit->GetType().reward;                           // killed

			scene->RemoveGameObject(unit->GetOwner());
			it = listUnits.erase(it);
		}
	}

	void TowerDefenseGame::UpdateProjectiles()
	{
		for (auto it = listProjectiles.begin(); it != listProjectiles.end();)
		{
			if ((*it)->IsFinished())
			{
				scene->RemoveGameObject((*it)->GetOwner());
				it = listProjectiles.erase(it);
			}
			else
				++it;
		}
	}

	void TowerDefenseGame::UpdateSpawnUnitsIfRequired(float dT)
	{
		spawnTimer.CountDown(dT);

		// The round is over when everything has spawned and no unit is left.
		if (listUnits.empty() && soldiersToSpawn == 0 && tanksToSpawn == 0)
		{
			if (waveCount == static_cast<int>(Waves.size()))
			{
				state = State::Victory;
				return;
			}
			roundTimer.CountDown(dT);
			if (roundTimer.TimeIsZero())
			{
				const Wave& wave = Waves[waveCount++];
				soldiersToSpawn = wave.soldierCount;
				tanksToSpawn = wave.tankCount;
				spawnTimer = Timer(wave.spawnInterval);
				roundTimer.ResetToMax();
			}
		}

		// Spawn one unit each time the spawn timer runs out.
		if ((soldiersToSpawn > 0 || tanksToSpawn > 0) && spawnTimer.TimeIsZero())
		{
			if (soldiersToSpawn > 0)
			{
				AddUnit(UnitSoldier);
				--soldiersToSpawn;
			}
			else
			{
				AddUnit(UnitTank);
				--tanksToSpawn;
			}
			spawnTimer.ResetToMax();
		}
	}

	void TowerDefenseGame::AddUnit(const UnitType& type)
	{
		auto* object = scene->CreateGameObject(type.name);
		object->GetTransform().Position = Level::TileToWorld(level.GetSpawnerPos());
		auto* sprite = object->AddComponent<SpriteRenderer>(type.color, glm::vec2(type.size * Level::TileSize), Layer::Unit);
		if (type.texture)
			sprite->SetTexture(type.texture); // loaded once by the ResourceManager, shared by all tanks
		listUnits.push_back(object->AddComponent<Unit>(*this, type));
	}

	void TowerDefenseGame::AddTurret(glm::ivec2 tile)
	{
		if (!level.CanBuildOn(tile.x, tile.y))
		{
			if (level.IsRoad(tile.x, tile.y))
				ShowMessage("YOU CANNOT BUILD ON THE ROAD");
			else if (tile.y >= 0 && tile.y < Level::TileCountY)
				ShowMessage("THERE IS ALREADY A TURRET HERE");
			return;
		}
		if (gold < turretSelected->cost)
		{
			ShowMessage("NOT ENOUGH GOLD");
			return;
		}
		gold -= turretSelected->cost;
		level.SetTurretOnTile(tile.x, tile.y, true);

		glm::vec3 position = Level::TileToWorld(Level::TileCenter(tile.x, tile.y));
		auto* barrel = scene->CreateGameObject("TurretBarrel");
		barrel->AddComponent<SpriteRenderer>(glm::vec4(0.1f, 0.1f, 0.1f, 1.f), glm::vec2(36.f, 12.f), Layer::Barrel);

		auto* base = scene->CreateGameObject(turretSelected->name);
		base->GetTransform().Position = position;
		base->AddComponent<SpriteRenderer>(turretSelected->color, glm::vec2(48.f), Layer::Turret);
		listTurrets.push_back(base->AddComponent<Turret>(*this, *turretSelected, tile, barrel));
	}

	void TowerDefenseGame::RemoveTurretAt(glm::ivec2 tile)
	{
		// Removing a turret gives half of its cost back.
		for (auto it = listTurrets.begin(); it != listTurrets.end(); ++it)
		{
			Turret* turret = *it;
			if (turret->GetTile() != tile) continue;

			gold += turret->GetType().cost / 2;
			level.SetTurretOnTile(tile.x, tile.y, false);
			scene->RemoveGameObject(turret->GetBarrel());
			scene->RemoveGameObject(turret->GetOwner());
			listTurrets.erase(it);
			return;
		}
	}

	bool TowerDefenseGame::IsUnitActive(const Unit* unit) const
	{
		return unit->IsAlive() && std::find(listUnits.begin(), listUnits.end(), unit) != listUnits.end();
	}

	void TowerDefenseGame::AddProjectile(glm::vec2 pos, glm::vec2 directionNormal, int damage)
	{
		auto* object = scene->CreateGameObject("Projectile");
		object->GetTransform().Position = Level::TileToWorld(pos);
		object->AddComponent<SpriteRenderer>(glm::vec4(1.f, 0.9f, 0.2f, 1.f), glm::vec2(8.f + 2.f * damage), Layer::Projectile);
		listProjectiles.push_back(object->AddComponent<Projectile>(*this, pos, directionNormal, damage));
	}

	void TowerDefenseGame::ShowMessage(const std::string& text)
	{
		message = text;
		messageTimer.ResetToMax();
	}

	// ------------------------------------------------------------------ Drawing

	void TowerDefenseGame::Draw(const gep::renderer::renderer_2d& renderer) const
	{
		const Camera& camera = scene->GetCamera();
		scene->Draw(renderer);

		// Health bars above damaged units.
		for (const Unit* unit : listUnits)
		{
			if (unit->GetHealthFraction() >= 1.f) continue;
			glm::vec2 top = glm::vec2(Level::TileToWorld(unit->GetPos())) + glm::vec2(0.f, 0.5f * unit->GetType().size * Level::TileSize + 6.f);
			renderer.draw_rect(top, { 34.f, 5.f }, { 0.f, 0.f, 0.f, 1.f }, camera);
			float width = 34.f * unit->GetHealthFraction();
			renderer.draw_rect({ top.x - 17.f + width * 0.5f, top.y }, { width, 5.f }, { 0.3f, 0.9f, 0.3f, 1.f }, camera);
		}

		// Placement preview: green = can build here, red = cannot.
		if (state == State::Playing && mouseTile.x >= 0 && mouseTile.x < Level::TileCountX && mouseTile.y >= 0 && mouseTile.y < Level::TileCountY)
		{
			bool ok = level.CanBuildOn(mouseTile.x, mouseTile.y) && gold >= turretSelected->cost;
			glm::vec2 center(Level::TileToWorld(Level::TileCenter(mouseTile.x, mouseTile.y)));
			renderer.draw_rect(center, glm::vec2(Level::TileSize), ok ? glm::vec4(0.f, 1.f, 0.f, 0.35f) : glm::vec4(1.f, 0.f, 0.f, 0.35f), camera);
		}

		DrawHud(renderer, camera);
	}

	void TowerDefenseGame::DrawHud(const gep::renderer::renderer_2d& renderer, const Camera& camera) const
	{
		const glm::vec4 white(1.f), yellow(1.f, 0.85f, 0.3f, 1.f), red(1.f, 0.4f, 0.35f, 1.f);

		// Top bar (80 px above the level).
		renderer.draw_rect({ 0.f, 320.f }, { 1280.f, 80.f }, { 0.12f, 0.12f, 0.12f, 1.f }, camera);
		std::string stats = "LIVES " + std::to_string(lives) + "   GOLD " + std::to_string(gold) +
			"   WAVE " + std::to_string(waveCount) + "/" + std::to_string(Waves.size());
		font::DrawText(renderer, camera, stats, { -628.f, 350.f }, 3.f, white);

		std::string turrets = std::string("1: GUN ") + std::to_string(TurretGun.cost) + "G" +
			"     2: CANNON " + std::to_string(TurretCannon.cost) + "G";
		font::DrawText(renderer, camera, turrets, { -628.f, 315.f }, 2.f, white);
		// Underline the selected turret type.
		float underlineX = turretSelected == &TurretGun ? -628.f : -628.f + font::MeasureWidth("1: GUN 40G     ", 2.f);
		float underlineW = font::MeasureWidth(turretSelected == &TurretGun ? "1: GUN 40G" : "2: CANNON 90G", 2.f);
		renderer.draw_rect({ underlineX + underlineW * 0.5f, 297.f }, { underlineW, 3.f }, yellow, camera);

		std::string status;
		int toSpawn = soldiersToSpawn + tanksToSpawn;
		if (toSpawn > 0 || !listUnits.empty())
			status = "ENEMIES LEFT " + std::to_string(toSpawn + static_cast<int>(listUnits.size()));
		else if (waveCount < static_cast<int>(Waves.size()))
			status = "NEXT WAVE IN " + std::to_string(static_cast<int>(std::ceil(roundTimer.GetTime())));
		font::DrawText(renderer, camera, status, { 250.f, 350.f }, 3.f, yellow);

		if (!messageTimer.TimeIsZero())
			font::DrawText(renderer, camera, message, { 250.f, 315.f }, 2.f, red);

		// Help overlay (H), like the tutorial's overlay image.
		if (overlayVisible && state == State::Playing)
		{
			renderer.draw_rect({ -440.f, -250.f }, { 380.f, 150.f }, { 0.f, 0.f, 0.f, 0.6f }, camera);
			font::DrawText(renderer, camera,
				"1 / 2       SELECT TURRET\nLEFT CLICK  BUILD TURRET\nRIGHT CLICK REMOVE TURRET\n            (HALF REFUND)\nR           RESTART\nH           HIDE THIS HELP",
				{ -615.f, -190.f }, 2.f, white);
		}

		// End of the game.
		if (state != State::Playing)
		{
			renderer.draw_rect({ 0.f, -40.f }, { 1280.f, 640.f }, { 0.f, 0.f, 0.f, 0.6f }, camera);
			font::DrawTextCentered(renderer, camera, state == State::Victory ? "VICTORY" : "DEFEAT",
				{ 0.f, 30.f }, 10.f, state == State::Victory ? yellow : red);
			font::DrawTextCentered(renderer, camera, "PRESS R TO PLAY AGAIN", { 0.f, -50.f }, 3.f, white);
		}
	}
}
