#include "Hud.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "../Renderer/BitmapFont.hpp"
#include "../Renderer/Camera.hpp"
#include "../Renderer/Renderer_2d.hpp"
#include "Components.hpp"
#include "GameSession.hpp"

namespace td::hud
{
	namespace font = gep::renderer::font;
	using gep::renderer::renderer_2d;

	namespace
	{
		constexpr glm::vec4 White{ 1.f, 1.f, 1.f, 1.f };
		constexpr glm::vec4 Grey{ 0.65f, 0.65f, 0.65f, 1.f };
		constexpr glm::vec4 Yellow{ 1.f, 0.85f, 0.3f, 1.f };
		constexpr glm::vec4 Red{ 1.f, 0.35f, 0.3f, 1.f };
		constexpr glm::vec4 Green{ 0.45f, 0.95f, 0.45f, 1.f };
		constexpr glm::vec4 Bar{ 0.12f, 0.12f, 0.12f, 1.f };

		const float Top = ScreenHeight * 0.5f;
		const float Bottom = -ScreenHeight * 0.5f;
		const float Left = -ScreenWidth * 0.5f;
		const float Right = ScreenWidth * 0.5f;

		std::string Format(const char* fmt, auto... args)
		{
			char buffer[160];
			std::snprintf(buffer, sizeof(buffer), fmt, args...);
			return buffer;
		}

		void DrawTopBar(const renderer_2d& r, const Camera& c, const GameSession& session, const HudState& state)
		{
			r.draw_rect({ 0.f, Top - TopBarHeight * 0.5f }, { ScreenWidth, TopBarHeight }, Bar, c);

			// Line 1: lives, gold, wave. Line 2: wave status.
			const auto& waves = session.GetWaves();
			const int shownWave = waves.IsCompleted() ? waves.GetTotalWaves() : waves.GetWaveNumber();
			const std::string stats = Format("LIVES %d   GOLD %d   WAVE %d/%d",
				session.GetLives(), session.GetGold(), shownWave, waves.GetTotalWaves());
			font::DrawText(r, c, stats, { Left + 12.f, Top - 10.f }, 2.5f, White);

			std::string status;
			switch (waves.GetPhase())
			{
			case WaveManager::Phase::Countdown:
				status = Format("NEXT WAVE IN %.0f S (SPACE TO START NOW)", std::ceil(waves.GetCountdown()));
				break;
			case WaveManager::Phase::Spawning:
				status = Format("WAVE IN PROGRESS - %d STILL TO COME, %d ON THE FIELD", waves.GetRemainingToSpawn(), session.ActiveEnemyCount());
				break;
			case WaveManager::Phase::Clearing:
				status = Format("WAVE IN PROGRESS - %d ENEMIES LEFT", session.ActiveEnemyCount());
				break;
			case WaveManager::Phase::Completed:
				status = Format("LAST WAVE - %d ENEMIES LEFT", session.ActiveEnemyCount());
				break;
			}
			font::DrawText(r, c, status, { Left + 12.f, Top - 35.f }, 1.5f, Grey);

			// Tower buttons: flat rectangles with name and cost.
			for (int i = 0; i < static_cast<int>(TowerType::Count); ++i)
			{
				const auto type = static_cast<TowerType>(i);
				const TowerDef& def = GetTowerDef(type);
				const Rect rect = TowerButton(i);
				const bool selected = state.selectedTower == type;
				const bool affordable = session.CanAfford(def.cost);

				r.draw_rect(rect.center, rect.size, selected ? glm::vec4(0.35f, 0.35f, 0.35f, 1.f) : glm::vec4(0.2f, 0.2f, 0.2f, 1.f), c);
				// Thin color strip identifies the tower type.
				r.draw_rect({ rect.center.x - rect.size.x * 0.5f + 4.f, rect.center.y }, { 8.f, rect.size.y }, def.color, c);

				const float left = rect.center.x - rect.size.x * 0.5f + 16.f;
				font::DrawText(r, c, Format("%d %s", i + 1, def.name), { left, rect.center.y + 15.f }, 2.f, selected ? Yellow : White);
				font::DrawText(r, c, Format("%d GOLD", def.cost), { left, rect.center.y - 3.f }, 2.f, affordable ? Grey : Red);
			}
		}

		void DrawBottomBar(const renderer_2d& r, const Camera& c, const GameSession& session, const HudState& state)
		{
			r.draw_rect({ 0.f, Bottom + BottomBarHeight * 0.5f }, { ScreenWidth, BottomBarHeight }, Bar, c);
			const float textTop = Bottom + BottomBarHeight * 0.5f + 7.f;

			std::string info = "1-3: TOWER   LMB: BUILD   RMB: SELL / CANCEL";
			if (state.selectedTower)
			{
				const TowerDef& def = GetTowerDef(*state.selectedTower);
				info = Format("%s: DAMAGE %.0f  RANGE %.0f  RELOAD %.1f S  (%s)", def.name, def.damage, def.range, def.cooldown, def.description);
			}
			else if (state.hoveredTile)
			{
				if (const Tower* tower = session.GetTowerAt(*state.hoveredTile))
					info = Format("%s TOWER - RIGHT CLICK TO SELL FOR %d GOLD", tower->GetDef().name, tower->GetSellValue());
			}
			font::DrawText(r, c, info, { Left + 10.f, textTop }, 2.f, Grey);

			std::string controls = "F SPEED  P PAUSE  R RESTART";
			if (state.speed > 1) controls = Format("SPEED X%d   ", state.speed) + controls;
			font::DrawText(r, c, controls, { Right - 10.f - font::MeasureWidth(controls, 2.f), textTop }, 2.f, Grey);
		}

		void DrawPlacement(const renderer_2d& r, const Camera& c, const GameSession& session, const HudState& state)
		{
			if (!state.hoveredTile || session.GetState() != GameSession::State::Playing) return;
			const glm::vec2 center = session.GetLevel().TileCenter(*state.hoveredTile);

			if (state.selectedTower)
			{
				// Green / red tile shows whether the selected tower can be built here.
				const auto result = session.CheckBuild(*state.selectedTower, *state.hoveredTile);
				const bool ok = result == GameSession::BuildResult::Ok;
				const glm::vec4 color = ok ? Green : Red;
				r.draw_rect(center, glm::vec2(Level::TileSize), glm::vec4(glm::vec3(color), 0.4f), c);
				DrawCircle(r, c, center, GetTowerDef(*state.selectedTower).range, glm::vec4(glm::vec3(color), 0.7f));
				if (!ok)
					font::DrawTextCentered(r, c, GameSession::DescribeBuildResult(result), center + glm::vec2(0.f, 44.f), 2.f, color);
			}
			else if (const Tower* tower = session.GetTowerAt(*state.hoveredTile))
			{
				DrawCircle(r, c, center, tower->GetDef().range, { 1.f, 1.f, 1.f, 0.6f });
			}
		}

		void DrawMessage(const renderer_2d& r, const Camera& c, const std::string& text, float y, float scale, glm::vec4 color)
		{
			r.draw_rect({ 0.f, y }, { font::MeasureWidth(text, scale) + 20.f, font::MeasureHeight(scale) + 12.f }, { 0.f, 0.f, 0.f, 0.6f }, c);
			font::DrawTextCentered(r, c, text, { 0.f, y }, scale, color, false);
		}

		void DrawGameOver(const renderer_2d& r, const Camera& c, const GameSession& session)
		{
			const bool victory = session.GetState() == GameSession::State::Victory;
			r.draw_rect({ 0.f, 0.f }, { ScreenWidth, ScreenHeight }, { 0.f, 0.f, 0.f, 0.7f }, c);

			font::DrawTextCentered(r, c, victory ? "VICTORY" : "DEFEAT", { 0.f, 90.f }, 8.f, victory ? Green : Red, false);
			const auto& waves = session.GetWaves();
			font::DrawTextCentered(r, c,
				Format("WAVES CLEARED %d/%d   ENEMIES KILLED %d   LIVES LEFT %d", waves.GetCompletedWaves(), waves.GetTotalWaves(), session.GetKills(), session.GetLives()),
				{ 0.f, 20.f }, 2.f, White, false);

			const Rect button = RestartButton();
			r.draw_rect(button.center, button.size, { 0.25f, 0.25f, 0.25f, 1.f }, c);
			font::DrawTextCentered(r, c, "RESTART (R)", button.center, 3.f, White, false);
		}
	}

	Rect TowerButton(int index)
	{
		return Rect{ { 160.f + index * 185.f, Top - TopBarHeight * 0.5f }, { 175.f, 46.f } };
	}

	Rect RestartButton()
	{
		return Rect{ { 0.f, -60.f }, { 260.f, 50.f } };
	}

	void DrawCircle(const renderer_2d& renderer, const Camera& camera, glm::vec2 center, float radius, glm::vec4 color, float thickness)
	{
		const int segments = 72;
		const float step = 6.2831853f / segments;
		const float length = radius * step + 1.f;
		for (int i = 0; i < segments; ++i)
		{
			const float angle = (i + 0.5f) * step;
			const glm::vec2 p = center + glm::vec2(std::cos(angle), std::sin(angle)) * radius;
			renderer.draw_rect(p, { thickness, length }, color, camera, angle);
		}
	}

	void Draw(const renderer_2d& renderer, const Camera& camera, const GameSession& session, const HudState& state)
	{
		DrawPlacement(renderer, camera, session, state);
		DrawTopBar(renderer, camera, session, state);
		DrawBottomBar(renderer, camera, session, state);

		const bool playing = session.GetState() == GameSession::State::Playing;
		if (playing && session.GetAnnouncementTime() > 0.f)
			DrawMessage(renderer, camera, session.GetAnnouncement(), Top - TopBarHeight - 30.f, 2.5f, White);
		if (state.toastTimer > 0.f)
			DrawMessage(renderer, camera, state.toast, Bottom + BottomBarHeight + 26.f, 2.f, state.toastIsError ? Red : Green);
		if (playing && state.paused)
			DrawMessage(renderer, camera, "PAUSED (P TO CONTINUE)", 0.f, 3.f, White);
		if (!playing)
			DrawGameOver(renderer, camera, session);
	}
}
