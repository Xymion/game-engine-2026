#pragma once
#include <optional>
#include <vector>
#include <glm/glm.hpp>

class Scene;

namespace td
{
	enum class TileType { Grass, Path, Blocked, Spawn, Base };

	struct TileCoord
	{
		int col = 0;
		int row = 0;
		bool operator==(const TileCoord&) const = default;
	};

	// The single playable level: a tile grid, the enemy route (waypoints) and the
	// placement rules. The layout is defined in code (Level.cpp).
	class Level
	{
	public:
		static constexpr int Columns = 20;
		static constexpr int Rows = 10;
		static constexpr float TileSize = 64.f;

		// World position of the map's top-left corner (world units, y up).
		static constexpr glm::vec2 Origin{ -640.f, 304.f };

		Level();

		// Creates the GameObjects that draw the map (tiles, spawn, base) in `scene`.
		void BuildVisuals(Scene& scene) const;

		auto GetTile(TileCoord c) const -> TileType;
		auto IsInside(TileCoord c) const -> bool { return c.col >= 0 && c.col < Columns && c.row >= 0 && c.row < Rows; }
		auto TileCenter(TileCoord c) const -> glm::vec2;
		auto WorldToTile(glm::vec2 world) const -> std::optional<TileCoord>;

		// Only free grass tiles are buildable (not route, decoration, spawn/base or other towers).
		auto IsBuildableTerrain(TileCoord c) const -> bool { return IsInside(c) && GetTile(c) == TileType::Grass; }
		auto IsOccupied(TileCoord c) const -> bool;
		auto SetOccupied(TileCoord c, bool occupied) -> void;

		auto& GetWaypoints() const { return waypoints; }
		auto GetSpawnPosition() const { return waypoints.front(); }
		auto GetBasePosition() const { return waypoints.back(); }

	private:
		std::vector<TileType> tiles;
		std::vector<bool> occupied;
		std::vector<glm::vec2> waypoints;

		auto Index(TileCoord c) const { return c.row * Columns + c.col; }
		auto Set(TileCoord c, TileType type) -> void { tiles[Index(c)] = type; }
	};
}
