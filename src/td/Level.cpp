#include "Level.hpp"
#include <cmath>
#include "../core/Scene.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "Definitions.hpp"

namespace td
{
	// Corners of the road in tile coordinates (col, row). Consecutive corners share a
	// row or a column. The first corner is the spawn point, the last one the base.
	static const TileCoord RouteCorners[] = {
		{ 0, 1 }, { 4, 1 }, { 4, 7 }, { 9, 7 }, { 9, 2 }, { 14, 2 }, { 14, 8 }, { 18, 8 }, { 18, 4 },
	};

	Level::Level()
		: isRoad(Columns * Rows, false), occupied(Columns * Rows, false)
	{
		const int cornerCount = static_cast<int>(std::size(RouteCorners));
		for (int i = 0; i < cornerCount; ++i)
		{
			waypoints.push_back(TileCenter(RouteCorners[i]));

			// Mark every tile between this corner and the next one as road.
			if (i + 1 < cornerCount)
			{
				TileCoord a = RouteCorners[i], b = RouteCorners[i + 1];
				int stepCol = (b.col > a.col) - (b.col < a.col);
				int stepRow = (b.row > a.row) - (b.row < a.row);
				for (TileCoord c = a; ; c.col += stepCol, c.row += stepRow)
				{
					isRoad[Index(c)] = true;
					if (c.col == b.col && c.row == b.row) break;
				}
			}
		}
	}

	glm::vec2 Level::TileCenter(TileCoord c) const
	{
		return { Origin.x + (c.col + 0.5f) * TileSize, Origin.y - (c.row + 0.5f) * TileSize };
	}

	std::optional<TileCoord> Level::WorldToTile(glm::vec2 world) const
	{
		TileCoord c{
			static_cast<int>(std::floor((world.x - Origin.x) / TileSize)),
			static_cast<int>(std::floor((Origin.y - world.y) / TileSize)) };
		if (!IsInside(c)) return std::nullopt;
		return c;
	}

	void Level::BuildVisuals(Scene& scene) const
	{
		for (int row = 0; row < Rows; ++row)
		{
			for (int col = 0; col < Columns; ++col)
			{
				TileCoord c{ col, row };
				auto* tile = scene.CreateGameObject("Tile");
				tile->GetTransform().Position = glm::vec3(TileCenter(c), 0.f);

				if (IsRoad(c))
				{
					tile->AddComponent<SpriteRenderer>(glm::vec4(0.78f, 0.66f, 0.45f, 1.f), glm::vec2(TileSize), Layer::Road);
				}
				else
				{
					// Checkerboard grass, so the buildable tiles are easy to tell apart.
					glm::vec4 grass = (col + row) % 2 == 0 ? glm::vec4(0.34f, 0.62f, 0.29f, 1.f) : glm::vec4(0.30f, 0.57f, 0.26f, 1.f);
					tile->AddComponent<SpriteRenderer>(grass, glm::vec2(TileSize), Layer::Ground);
				}
			}
		}

		auto* spawn = scene.CreateGameObject("Spawn");
		spawn->GetTransform().Position = glm::vec3(waypoints.front(), 0.f);
		spawn->AddComponent<SpriteRenderer>(glm::vec4(0.55f, 0.25f, 0.8f, 1.f), glm::vec2(44.f), Layer::Building);

		auto* base = scene.CreateGameObject("Base");
		base->GetTransform().Position = glm::vec3(GetBasePosition(), 0.f);
		base->AddComponent<SpriteRenderer>(glm::vec4(0.65f, 0.62f, 0.58f, 1.f), glm::vec2(54.f), Layer::Building);
	}
}
