#include "Level.hpp"
#include <cmath>
#include <queue>
#include "../core/Scene.hpp"
#include "../Renderer/SpriteRenderer.hpp"

namespace td
{
	// The level layout. '.' grass (towers can be built here), '#' road,
	// 'S' enemy spawner, 'T' target (the base the player defends).
	static const char* LevelMap[Level::TileCountY] = {
		"....................",
		"S####...............",
		"....#....######.....",
		"....#....#....#.....",
		"....#....#....#...T.",
		"....#....#....#...#.",
		"....#....#....#...#.",
		"....######....#...#.",
		"..............#####.",
		"....................",
	};

	Level::Level()
		: listTiles(TileCountX * TileCountY)
	{
		for (int y = 0; y < TileCountY; ++y)
		{
			for (int x = 0; x < TileCountX; ++x)
			{
				Tile& tile = GetTile(x, y);
				switch (LevelMap[y][x])
				{
				case '#': tile.type = TileType::Road; break;
				case 'S': tile.type = TileType::Spawner; spawnerX = x; spawnerY = y; break;
				case 'T': tile.type = TileType::Target; targetX = x; targetY = y; break;
				default: tile.type = TileType::Grass; break;
				}
			}
		}
		CalculateFlowField();
	}

	void Level::CreateTileObjects(Scene& scene) const
	{
		for (int y = 0; y < TileCountY; ++y)
		{
			for (int x = 0; x < TileCountX; ++x)
			{
				glm::vec4 color;
				switch (GetTile(x, y).type)
				{
				case TileType::Road: color = { 0.78f, 0.66f, 0.45f, 1.f }; break;
				case TileType::Spawner: color = { 0.55f, 0.25f, 0.70f, 1.f }; break;
				case TileType::Target: color = { 0.25f, 0.45f, 0.85f, 1.f }; break;
				default: // checkerboard grass, like the tutorial's background
					color = (x + y) % 2 == 0 ? glm::vec4(0.34f, 0.62f, 0.29f, 1.f) : glm::vec4(0.30f, 0.57f, 0.26f, 1.f);
					break;
				}
				auto* tile = scene.CreateGameObject("Tile");
				tile->GetTransform().Position = TileToWorld(TileCenter(x, y));
				tile->AddComponent<SpriteRenderer>(color, glm::vec2(TileSize), Layer::Tile);
			}
		}
	}

	bool Level::IsRoad(int x, int y) const
	{
		return IsInside(x, y) && GetTile(x, y).type != TileType::Grass;
	}

	bool Level::CanBuildOn(int x, int y) const
	{
		return IsInside(x, y) && GetTile(x, y).type == TileType::Grass && !GetTile(x, y).hasTurret;
	}

	void Level::SetTurretOnTile(int x, int y, bool hasTurret)
	{
		if (IsInside(x, y)) GetTile(x, y).hasTurret = hasTurret;
	}

	glm::vec2 Level::GetFlowDirection(int x, int y) const
	{
		if (!IsInside(x, y)) return { 0.f, 0.f };
		const Tile& tile = GetTile(x, y);
		glm::vec2 direction(static_cast<float>(tile.flowDirectionX), static_cast<float>(tile.flowDirectionY));
		return glm::length(direction) > 0.f ? glm::normalize(direction) : direction;
	}

	void Level::CalculateFlowField()
	{
		// 1) Distances: breadth-first search from the target over the road tiles.
		std::queue<glm::ivec2> tilesToCheck;
		GetTile(targetX, targetY).flowDistance = 0;
		tilesToCheck.push({ targetX, targetY });

		const glm::ivec2 neighbors[4] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
		while (!tilesToCheck.empty())
		{
			glm::ivec2 current = tilesToCheck.front();
			tilesToCheck.pop();
			for (const glm::ivec2& offset : neighbors)
			{
				glm::ivec2 n = current + offset;
				if (IsRoad(n.x, n.y) && GetTile(n.x, n.y).flowDistance == FlowDistanceMax)
				{
					GetTile(n.x, n.y).flowDistance = GetTile(current.x, current.y).flowDistance + 1;
					tilesToCheck.push(n);
				}
			}
		}

		// 2) Directions: every road tile points to its neighbor with the smallest distance.
		for (int y = 0; y < TileCountY; ++y)
		{
			for (int x = 0; x < TileCountX; ++x)
			{
				Tile& tile = GetTile(x, y);
				int best = tile.flowDistance;
				for (const glm::ivec2& offset : neighbors)
				{
					int nx = x + offset.x, ny = y + offset.y;
					if (IsInside(nx, ny) && GetTile(nx, ny).flowDistance < best)
					{
						best = GetTile(nx, ny).flowDistance;
						tile.flowDirectionX = offset.x;
						tile.flowDirectionY = offset.y;
					}
				}
			}
		}
	}

	glm::vec3 Level::TileToWorld(glm::vec2 tilePos)
	{
		return { TopLeft.x + tilePos.x * TileSize, TopLeft.y - tilePos.y * TileSize, 0.f };
	}

	glm::vec2 Level::WorldToTile(glm::vec2 world)
	{
		return { (world.x - TopLeft.x) / TileSize, (TopLeft.y - world.y) / TileSize };
	}
}
