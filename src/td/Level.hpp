#pragma once
#include <vector>
#include <glm/glm.hpp>

class Scene;

namespace td
{
	// Draw order of the sprites (lower layers are drawn first).
	namespace Layer
	{
		constexpr int Ground = 0;
		constexpr int Tile = 1;
		constexpr int Turret = 10;
		constexpr int Unit = 20;
		constexpr int Barrel = 30;
		constexpr int Projectile = 40;
	}

	// The level: a grid of tiles defined in code. Positions inside the game logic are in
	// tile units (x right, y down, like the tutorial); TileToWorld converts them to engine
	// world coordinates (pixels, y up) for the Transform and the Camera.
	//
	// Enemies find their way with a flow field (as in the tutorial): a breadth-first search
	// from the target over the road tiles stores, for every road tile, the direction
	// towards the target. Because the road is fixed, this gives one predefined route.
	class Level
	{
	public:
		static constexpr int TileCountX = 20;
		static constexpr int TileCountY = 10;
		static constexpr float TileSize = 64.f;                 // pixels per tile
		static constexpr glm::vec2 TopLeft{ -640.f, 280.f };    // world position of tile (0, 0)'s corner

		Level();

		// Creates the GameObjects that show the tiles.
		void CreateTileObjects(Scene& scene) const;

		bool IsRoad(int x, int y) const;
		bool CanBuildOn(int x, int y) const;         // grass and no turret on it
		void SetTurretOnTile(int x, int y, bool hasTurret);

		glm::vec2 GetSpawnerPos() const { return TileCenter(spawnerX, spawnerY); }
		glm::vec2 GetTargetPos() const { return TileCenter(targetX, targetY); }
		// Direction (normalized) from tile (x, y) towards the next tile of the route.
		glm::vec2 GetFlowDirection(int x, int y) const;

		static glm::vec2 TileCenter(int x, int y) { return { x + 0.5f, y + 0.5f }; }
		static glm::vec3 TileToWorld(glm::vec2 tilePos);
		static glm::vec2 WorldToTile(glm::vec2 world);

	private:
		enum class TileType { Grass, Road, Spawner, Target };

		static constexpr int FlowDistanceMax = 9999;

		struct Tile
		{
			TileType type = TileType::Grass;
			bool hasTurret = false;
			int flowDirectionX = 0;
			int flowDirectionY = 0;
			int flowDistance = FlowDistanceMax;
		};

		std::vector<Tile> listTiles;
		int spawnerX = 0, spawnerY = 0;
		int targetX = 0, targetY = 0;

		bool IsInside(int x, int y) const { return x >= 0 && x < TileCountX && y >= 0 && y < TileCountY; }
		Tile& GetTile(int x, int y) { return listTiles[x + y * TileCountX]; }
		const Tile& GetTile(int x, int y) const { return listTiles[x + y * TileCountX]; }
		void CalculateFlowField();
	};
}
