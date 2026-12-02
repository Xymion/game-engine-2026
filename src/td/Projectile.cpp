#include "Projectile.hpp"
#include "../core/GameObject.hpp"
#include "TowerDefenseGame.hpp"

namespace td
{
	Projectile::Projectile(GameObject* owner, TowerDefenseGame& game, glm::vec2 pos, glm::vec2 directionNormal, int damage)
		: IComponent(owner), game(game), pos(pos), directionNormal(directionNormal), damage(damage)
	{
	}

	void Projectile::Update(float dT)
	{
		if (collisionOccurred) return;

		float distanceMove = Speed * dT;
		pos += directionNormal * distanceMove;
		distanceTraveled += distanceMove;
		GetOwner()->GetTransform().Position = Level::TileToWorld(pos);

		if (distanceTraveled >= DistanceTraveledMax)
			collisionOccurred = true;

		// Damage the first living unit we touch.
		for (Unit* unit : game.GetUnits())
		{
			if (!collisionOccurred && unit->IsAlive() && unit->CheckOverlap(pos, Size))
			{
				unit->RemoveHealth(damage);
				collisionOccurred = true;
			}
		}
	}
}
