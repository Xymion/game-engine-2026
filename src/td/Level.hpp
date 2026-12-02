#pragma once
#include <optional>
#include <vector>
#include <glm/glm.hpp>

class Scene;

namespace td
{
	struct TileCoord
	{
		int col = 0;
		int row = 0;
	};

	// The level: a grid of grass tiles with a road (the enemy route) through it.
	// Enemies walk along the road's waypoints; towers can only be built on free grass.
	class Level
	{
	public:
		static constexpr int Columns = 20;
		static constexpr int Rows = 10;
		static constexpr float TileSize = 64.f;
		static constexpr glm::vec2 Origin{ -640.f, 304.f }; // world position of the top-left corner

		Level();

		// Creates the GameObjects that draw the map.
		void BuildVisuals(Scene& scene) const;

		bool IsInside(TileCoord c) const { return c.col >= 0 && c.col < Columns && c.row >= 0 && c.row < Rows; }
		bool IsRoad(TileCoord c) const { return isRoad[Index(c)]; }
		bool IsOccupied(TileCoord c) const { return occupied[Index(c)]; }
		void SetOccupied(TileCoord c, bool value) { occupied[Index(c)] = value; }

		glm::vec2 TileCenter(TileCoord c) const;
		std::optional<TileCoord> WorldToTile(glm::vec2 world) const;

		const std::vector<glm::vec2>& GetWaypoints() const { return waypoints; }
		glm::vec2 GetBasePosition() const { return waypoints.back(); }

	private:
		std::vector<bool> isRoad;
		std::vector<bool> occupied;
		std::vector<glm::vec2> waypoints;

		int Index(TileCoord c) const { return c.row * Columns + c.col; }
	};
}
