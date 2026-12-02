#include "Level.hpp"
#include <cmath>
#include <string>
#include "../core/Scene.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "Layers.hpp"
#include "Effects.hpp"

namespace td
{
	namespace
	{
		// Route corners in tile coordinates (col, row). Consecutive points share a row or a column.
		constexpr TileCoord RouteCorners[] = {
			{ 0, 1 }, { 4, 1 }, { 4, 7 }, { 9, 7 }, { 9, 2 }, { 14, 2 }, { 14, 8 }, { 18, 8 }, { 18, 4 },
		};

		// Decorative rocks / trees: not on the route and not buildable.
		constexpr TileCoord BlockedTiles[] = {
			{ 2, 4 }, { 7, 4 }, { 12, 5 }, { 16, 1 }, { 11, 9 }, { 1, 8 }, { 6, 9 }, { 16, 6 }, { 7, 0 },
		};

		int Sign(int v) { return (v > 0) - (v < 0); }
	}

	Level::Level()
		: tiles(Columns * Rows, TileType::Grass),
		occupied(Columns * Rows, false)
	{
		// Rasterize the route between consecutive corners.
		for (std::size_t i = 0; i + 1 < std::size(RouteCorners); ++i)
		{
			TileCoord a = RouteCorners[i], b = RouteCorners[i + 1];
			TileCoord step{ Sign(b.col - a.col), Sign(b.row - a.row) };
			for (TileCoord c = a; ; c = { c.col + step.col, c.row + step.row })
			{
				Set(c, TileType::Path);
				if (c == b) break;
			}
		}
		for (auto c : BlockedTiles)
		{
			Set(c, TileType::Blocked);
		}
		Set(RouteCorners[0], TileType::Spawn);
		Set(RouteCorners[std::size(RouteCorners) - 1], TileType::Base);

		// Enemies start just outside the left edge so they walk in through the spawn portal.
		glm::vec2 first = TileCenter(RouteCorners[0]);
		waypoints.push_back(first - glm::vec2(TileSize, 0.f));
		for (auto c : RouteCorners)
		{
			waypoints.push_back(TileCenter(c));
		}
	}

	auto Level::GetTile(TileCoord c) const -> TileType
	{
		return IsInside(c) ? tiles[Index(c)] : TileType::Blocked;
	}

	auto Level::TileCenter(TileCoord c) const -> glm::vec2
	{
		return { Origin.x + (c.col + 0.5f) * TileSize, Origin.y - (c.row + 0.5f) * TileSize };
	}

	auto Level::WorldToTile(glm::vec2 world) const -> std::optional<TileCoord>
	{
		TileCoord c{
			static_cast<int>(std::floor((world.x - Origin.x) / TileSize)),
			static_cast<int>(std::floor((Origin.y - world.y) / TileSize)) };
		if (!IsInside(c)) return std::nullopt;
		return c;
	}

	auto Level::IsOccupied(TileCoord c) const -> bool
	{
		return IsInside(c) && occupied[Index(c)];
	}

	auto Level::SetOccupied(TileCoord c, bool value) -> void
	{
		if (IsInside(c)) occupied[Index(c)] = value;
	}

	void Level::BuildVisuals(Scene& scene) const
	{
		const glm::vec4 grassA{ 0.34f, 0.62f, 0.29f, 1.f };
		const glm::vec4 grassB{ 0.31f, 0.58f, 0.27f, 1.f };
		const glm::vec4 path{ 0.78f, 0.66f, 0.45f, 1.f };
		const glm::vec4 pathEdge{ 0.66f, 0.54f, 0.36f, 1.f };

		for (int row = 0; row < Rows; ++row)
		{
			for (int col = 0; col < Columns; ++col)
			{
				TileCoord c{ col, row };
				TileType type = GetTile(c);
				auto* tile = scene.CreateGameObject("Tile");
				tile->GetTransform().Position = glm::vec3(TileCenter(c), 0.f);

				const bool isRoute = type == TileType::Path || type == TileType::Spawn || type == TileType::Base;
				const glm::vec4 ground = isRoute ? pathEdge : ((col + row) % 2 == 0 ? grassA : grassB);
				tile->AddComponent<SpriteRenderer>(ground, glm::vec2(TileSize), Layer::Ground);
				if (isRoute)
				{
					// Slightly inset lighter square: the route reads as a sandy road with edges.
					tile->AddComponent<SpriteRenderer>(path, glm::vec2(TileSize - 6.f), Layer::GroundDetail);
				}
				else
				{
					// Faint inner square marks buildable grass cells as a grid.
					tile->AddComponent<SpriteRenderer>(ground * 1.06f, glm::vec2(TileSize - 4.f), Layer::GroundDetail);
				}

				if (type == TileType::Blocked)
				{
					if ((col * 7 + row * 3) % 2 == 0)
					{
						// Rock: two overlapping rotated grey squares.
						auto* rock = tile->AddComponent<SpriteRenderer>(glm::vec4(0.42f, 0.42f, 0.46f, 1.f), glm::vec2(36.f), Layer::Decoration);
						rock->SetLocalRotation(0.5f);
						auto* top = tile->AddComponent<SpriteRenderer>(glm::vec4(0.58f, 0.58f, 0.62f, 1.f), glm::vec2(20.f), Layer::Decoration + 1);
						top->SetLocalOffset({ -4.f, 5.f });
						top->SetLocalRotation(0.2f);
					}
					else
					{
						// Tree: dark green crown with a lighter highlight.
						auto* crown = tile->AddComponent<SpriteRenderer>(glm::vec4(0.16f, 0.40f, 0.18f, 1.f), glm::vec2(42.f), Layer::Decoration);
						crown->SetLocalRotation(0.785f);
						auto* light = tile->AddComponent<SpriteRenderer>(glm::vec4(0.26f, 0.55f, 0.26f, 1.f), glm::vec2(20.f), Layer::Decoration + 1);
						light->SetLocalOffset({ -5.f, 5.f });
						light->SetLocalRotation(0.785f);
					}
				}
			}
		}

		// Spawn portal: rotating purple diamonds.
		{
			auto* spawn = scene.CreateGameObject("Spawn");
			spawn->GetTransform().Position = glm::vec3(TileCenter(RouteCorners[0]), 0.f);
			spawn->AddComponent<SpriteRenderer>(glm::vec4(0.35f, 0.12f, 0.50f, 1.f), glm::vec2(46.f), Layer::Decoration);
			spawn->AddComponent<SpriteRenderer>(glm::vec4(0.65f, 0.30f, 0.90f, 1.f), glm::vec2(30.f), Layer::Decoration + 1);
			spawn->AddComponent<SpriteRenderer>(glm::vec4(0.95f, 0.85f, 1.00f, 1.f), glm::vec2(12.f), Layer::Decoration + 2);
			spawn->AddComponent<Spinner>(1.5f);
		}

		// Base: a small castle built from rectangles.
		{
			auto* base = scene.CreateGameObject("Base");
			base->GetTransform().Position = glm::vec3(GetBasePosition(), 0.f);
			const glm::vec4 stone{ 0.70f, 0.67f, 0.62f, 1.f }, dark{ 0.38f, 0.35f, 0.32f, 1.f };
			base->AddComponent<SpriteRenderer>(dark, glm::vec2(56.f, 46.f), Layer::Decoration)->SetLocalOffset({ 0.f, -4.f });
			base->AddComponent<SpriteRenderer>(stone, glm::vec2(50.f, 40.f), Layer::Decoration + 1)->SetLocalOffset({ 0.f, -4.f });
			for (float x : { -20.f, 0.f, 20.f })
			{
				base->AddComponent<SpriteRenderer>(dark, glm::vec2(14.f, 14.f), Layer::Decoration)->SetLocalOffset({ x, 20.f });
				base->AddComponent<SpriteRenderer>(stone, glm::vec2(10.f, 10.f), Layer::Decoration + 1)->SetLocalOffset({ x, 20.f });
			}
			base->AddComponent<SpriteRenderer>(glm::vec4(0.35f, 0.22f, 0.12f, 1.f), glm::vec2(12.f, 18.f), Layer::Decoration + 2)->SetLocalOffset({ 0.f, -15.f });
			base->AddComponent<SpriteRenderer>(glm::vec4(0.85f, 0.15f, 0.15f, 1.f), glm::vec2(14.f, 9.f), Layer::Decoration + 2)->SetLocalOffset({ 7.f, 33.f });
			base->AddComponent<SpriteRenderer>(dark, glm::vec2(2.f, 18.f), Layer::Decoration + 2)->SetLocalOffset({ 0.f, 32.f });
		}
	}
}
