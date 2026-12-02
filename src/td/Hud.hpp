#pragma once
#include <cmath>
#include <optional>
#include <string>
#include <glm/glm.hpp>
#include "Definitions.hpp"
#include "Level.hpp"

class Camera;
namespace gep::renderer { class renderer_2d; }

namespace td
{
	class GameSession;

	struct Rect
	{
		glm::vec2 center;
		glm::vec2 size;
		bool Contains(glm::vec2 p) const
		{
			return std::abs(p.x - center.x) <= size.x * 0.5f && std::abs(p.y - center.y) <= size.y * 0.5f;
		}
	};

	// What the HUD needs to know about the player's interaction this frame.
	struct HudState
	{
		std::optional<TowerType> selectedTower;
		std::optional<TileCoord> hoveredTile;
		glm::vec2 mouseWorld{ 0.f };
		std::string toast;          // short feedback message (e.g. "NOT ENOUGH GOLD")
		float toastTimer = 0.f;
		bool toastIsError = false;
		int speed = 1;
		bool paused = false;
	};

	// Screen-space user interface drawn with renderer_2d and the bitmap font.
	// Layout helpers are shared with TowerDefenseGame for mouse hit-testing.
	namespace hud
	{
		constexpr float ScreenWidth = 1280.f;
		constexpr float ScreenHeight = 720.f;
		constexpr float TopBarHeight = 56.f;
		constexpr float BottomBarHeight = 24.f;

		Rect TowerButton(int index);
		Rect RestartButton();

		void Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera, const GameSession& session, const HudState& state);

		// A circle outline built from short rotated segments.
		void DrawCircle(const gep::renderer::renderer_2d& renderer, const Camera& camera, glm::vec2 center, float radius, glm::vec4 color, float thickness = 2.f);
	}
}
