#include "TowerDefenseGame.hpp"
#include <cstdlib>
#include <SDL3/SDL_log.h>
#include "../core/InputSystem.hpp"
#include "../core/Scene.hpp"
#include "../Renderer/Renderer_2d.hpp"
#include "Components.hpp"

namespace td
{
	TowerDefenseGame::TowerDefenseGame()
		: session(std::make_unique<GameSession>())
	{
		// Development aid: GEP_AUTOPLAY=1 builds a fixed set of towers and skips the
		// countdowns, which allows playing the whole level unattended (see README).
		autoplay = std::getenv("GEP_AUTOPLAY") != nullptr;
	}

	void TowerDefenseGame::Restart()
	{
		session = std::make_unique<GameSession>();
		hud.selectedTower.reset();
		hud.paused = false;
		autoplayStep = 0;
		Toast("GAME RESTARTED", false);
		SDL_Log("Game restarted");
	}

	bool TowerDefenseGame::HandleEscape()
	{
		if (hud.selectedTower)
		{
			hud.selectedTower.reset();
			return true;
		}
		return false;
	}

	void TowerDefenseGame::Toast(std::string text, bool error)
	{
		hud.toast = std::move(text);
		hud.toastTimer = 1.8f;
		hud.toastIsError = error;
	}

	void TowerDefenseGame::TryBuild(TileCoord tile)
	{
		if (!hud.selectedTower) return;
		const auto type = *hud.selectedTower;
		const auto result = session->BuildTower(type, tile);
		if (result == GameSession::BuildResult::Ok)
		{
			Toast(std::string(GetTowerDef(type).name) + " BUILT", false);
		}
		else
		{
			Toast(GameSession::DescribeBuildResult(result), true);
		}
	}

	void TowerDefenseGame::HandleInput()
	{
		const auto& input = InputManager::Instance();
		const bool playing = session->GetState() == GameSession::State::Playing;

		if (input.IsKeyDown(SDLK_R))
		{
			Restart();
			return;
		}

		if (!playing)
		{
			if (input.IsMouseDown(SDL_BUTTON_LEFT) && hud::RestartButton().Contains(hud.mouseWorld))
			{
				Restart();
			}
			return;
		}

		if (input.IsKeyDown(SDLK_P)) hud.paused = !hud.paused;
		if (input.IsKeyDown(SDLK_F)) hud.speed = hud.speed >= 3 ? 1 : hud.speed + 1;
		if (input.IsKeyDown(SDLK_SPACE))
		{
			if (session->GetWaves().GetPhase() == WaveManager::Phase::Countdown)
				session->GetWaves().StartNextWaveNow();
			else
				Toast("WAIT UNTIL THE CURRENT WAVE IS CLEARED", true);
		}

		const SDL_Keycode hotkeys[] = { SDLK_1, SDLK_2, SDLK_3 };
		for (int i = 0; i < static_cast<int>(TowerType::Count); ++i)
		{
			if (input.IsKeyDown(hotkeys[i]))
			{
				const auto type = static_cast<TowerType>(i);
				hud.selectedTower = hud.selectedTower == type ? std::nullopt : std::optional(type);
			}
		}

		if (hud.paused) return;

		if (input.IsMouseDown(SDL_BUTTON_LEFT))
		{
			bool onButton = false;
			for (int i = 0; i < static_cast<int>(TowerType::Count); ++i)
			{
				if (hud::TowerButton(i).Contains(hud.mouseWorld))
				{
					const auto type = static_cast<TowerType>(i);
					hud.selectedTower = hud.selectedTower == type ? std::nullopt : std::optional(type);
					onButton = true;
				}
			}
			if (!onButton && hud.hoveredTile)
			{
				if (hud.selectedTower)
					TryBuild(*hud.hoveredTile);
				else if (!session->GetTowerAt(*hud.hoveredTile))
					Toast("SELECT A TOWER FIRST (1-3)", true);
			}
		}

		if (input.IsMouseDown(SDL_BUTTON_RIGHT))
		{
			if (hud.selectedTower)
			{
				hud.selectedTower.reset();
			}
			else if (hud.hoveredTile && session->GetTowerAt(*hud.hoveredTile))
			{
				const int refund = session->SellTower(*hud.hoveredTile);
				Toast("TOWER SOLD FOR " + std::to_string(refund) + " G", false);
			}
		}
	}

	void TowerDefenseGame::RunAutoplay()
	{
		// Build order (tower, tile). Tiles are grass cells next to the route.
		static const std::pair<TowerType, TileCoord> plan[] = {
			{ TowerType::Archer, { 5, 2 } }, { TowerType::Archer, { 3, 6 } }, { TowerType::Frost, { 8, 6 } },
			{ TowerType::Cannon, { 10, 3 } }, { TowerType::Archer, { 8, 3 } }, { TowerType::Cannon, { 5, 6 } },
			{ TowerType::Archer, { 13, 3 } }, { TowerType::Frost, { 15, 5 } }, { TowerType::Cannon, { 13, 7 } },
			{ TowerType::Archer, { 15, 7 } }, { TowerType::Cannon, { 17, 7 } }, { TowerType::Archer, { 10, 6 } },
			{ TowerType::Cannon, { 19, 5 } }, { TowerType::Archer, { 17, 3 } }, { TowerType::Frost, { 10, 1 } },
		};
		if (autoplayStep < std::size(plan))
		{
			const auto& [type, tile] = plan[autoplayStep];
			const auto result = session->BuildTower(type, tile);
			if (result == GameSession::BuildResult::Ok)
			{
				SDL_Log("[autoplay] built %s at (%d,%d), gold left %d", GetTowerDef(type).name, tile.col, tile.row, session->GetGold());
				++autoplayStep;
			}
			else if (result != GameSession::BuildResult::NotEnoughGold)
			{
				SDL_Log("[autoplay] cannot build at (%d,%d): %s", tile.col, tile.row, GameSession::DescribeBuildResult(result));
				++autoplayStep;
			}
		}
		if (session->GetWaves().GetPhase() == WaveManager::Phase::Countdown)
		{
			session->GetWaves().StartNextWaveNow();
		}
	}

	void TowerDefenseGame::Update(float deltaTime, glm::vec2 mouseWorld)
	{
		hud.mouseWorld = mouseWorld;
		hud.hoveredTile = session->GetLevel().WorldToTile(mouseWorld);
		hud.toastTimer = std::max(0.f, hud.toastTimer - deltaTime);

		HandleInput();
		if (autoplay && session->GetState() == GameSession::State::Playing) RunAutoplay();

		const float scaled = hud.paused ? 0.f : deltaTime * static_cast<float>(hud.speed);
		session->Update(scaled);
	}

	void TowerDefenseGame::Draw(const gep::renderer::renderer_2d& renderer) const
	{
		session->Draw(renderer);
		hud::Draw(renderer, session->GetScene().GetCamera(), *session, hud);
	}
}
