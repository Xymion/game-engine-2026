#pragma once
#include <memory>
#include <glm/glm.hpp>
#include "GameSession.hpp"
#include "Hud.hpp"

namespace gep::renderer { class renderer_2d; }

namespace td
{
	// Top-level gameplay controller: translates player input into GameSession
	// actions (select / build / sell / start wave / restart), manages pause and game
	// speed, and draws the world plus the HUD.
	class TowerDefenseGame
	{
	public:
		TowerDefenseGame();

		// `mouseWorld` is the cursor in world coordinates (from the main loop).
		void Update(float deltaTime, glm::vec2 mouseWorld);
		void Draw(const gep::renderer::renderer_2d& renderer) const;

		// ESC handling: returns true if ESC was consumed (e.g. cancelled a selection).
		bool HandleEscape();
		void Restart();

		auto& GetSession() const { return *session; }

	private:
		std::unique_ptr<GameSession> session;
		HudState hud;
		bool autoplay = false;
		std::size_t autoplayStep = 0;

		void HandleInput();
		void TryBuild(TileCoord tile);
		void Toast(std::string text, bool error);
		void RunAutoplay();
	};
}
