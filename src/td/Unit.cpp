#include "Unit.hpp"
#include <cmath>
#include "../core/GameObject.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "TowerDefenseGame.hpp"

namespace td
{
	Unit::Unit(GameObject* owner, TowerDefenseGame& game, const UnitType& type)
		: IComponent(owner), game(game), type(type), pos(game.GetLevel().GetSpawnerPos()), healthCurrent(type.healthMax)
	{
	}

	void Unit::Start()
	{
		sprite = GetOwner()->GetComponent<SpriteRenderer>();
	}

	void Unit::Update(float dT)
	{
		timerJustHurt.CountDown(dT);
		if (sprite)
			sprite->SetColor(timerJustHurt.TimeIsZero() ? type.color : glm::vec4(1.f, 0.f, 0.f, 1.f));

		const Level& level = game.GetLevel();
		glm::vec2 target = level.GetTargetPos();
		float distanceToTarget = glm::length(target - pos);
		if (distanceToTarget < 0.1f)
		{
			reachedTarget = true;
			return;
		}

		// Head for the center of the next tile on the route. Walking from center to center
		// keeps the unit in the middle of the road.
		int tileX = static_cast<int>(std::floor(pos.x));
		int tileY = static_cast<int>(std::floor(pos.y));
		glm::vec2 nextTile = Level::TileCenter(tileX, tileY) + level.GetFlowDirection(tileX, tileY);
		if (tileX == static_cast<int>(target.x) && tileY == static_cast<int>(target.y))
			nextTile = target;

		glm::vec2 toNext = nextTile - pos;
		if (glm::length(toNext) < 0.0001f) return;
		glm::vec2 direction = glm::normalize(toNext);

		// Like the tutorial: don't move if that would walk into another unit ahead of us.
		for (Unit* other : game.GetUnits())
		{
			if (other == this || !other->CheckOverlap(pos, type.size)) continue;
			glm::vec2 toOther = other->pos - pos;
			if (glm::length(toOther) > 0.01f && glm::dot(glm::normalize(toOther), direction) > 0.7f)
				return;
		}

		float distanceMove = std::min(type.speed * dT, glm::length(toNext));
		pos += direction * distanceMove;
		GetOwner()->GetTransform().Position = Level::TileToWorld(pos);
	}

	bool Unit::CheckOverlap(glm::vec2 posOther, float sizeOther) const
	{
		return glm::length(posOther - pos) <= (sizeOther + type.size) / 2.f;
	}

	void Unit::RemoveHealth(int damage)
	{
		if (damage <= 0 || !IsAlive()) return;
		healthCurrent = std::max(0, healthCurrent - damage);
		timerJustHurt.ResetToMax();
	}
}
