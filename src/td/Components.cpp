#include "Components.hpp"
#include <algorithm>
#include <cmath>
#include "../core/GameObject.hpp"
#include "../core/Scene.hpp"
#include "../Renderer/Renderer_2d.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "GameSession.hpp"
#include "Layers.hpp"

namespace td
{
	// ------------------------------------------------------------------ Health
	float Health::TakeDamage(float amount)
	{
		const float applied = std::min(std::max(amount, 0.f), current);
		current -= applied;
		return applied;
	}

	// ------------------------------------------------------------ PathFollower
	PathFollower::PathFollower(GameObject* owner, const std::vector<glm::vec2>& waypoints, float speed)
		: IComponent(owner), waypoints(waypoints), speed(speed)
	{
		if (!waypoints.empty())
		{
			owner->GetTransform().Position = glm::vec3(waypoints.front(), 0.f);
		}
	}

	void PathFollower::Update(float deltaTime)
	{
		if (reachedEnd || nextWaypoint >= waypoints.size())
		{
			reachedEnd = true;
			return;
		}

		auto& position = owner->GetTransform().Position;
		float remaining = speed * speedMultiplier * deltaTime;

		// Consume the movement budget across as many waypoints as needed this frame.
		while (remaining > 0.f && nextWaypoint < waypoints.size())
		{
			const glm::vec2 current(position);
			const glm::vec2 toTarget = waypoints[nextWaypoint] - current;
			const float distance = glm::length(toTarget);
			if (distance <= remaining)
			{
				position = glm::vec3(waypoints[nextWaypoint], position.z);
				travelled += distance;
				remaining -= distance;
				++nextWaypoint;
			}
			else
			{
				direction = toTarget / distance;
				position += glm::vec3(direction * remaining, 0.f);
				travelled += remaining;
				remaining = 0.f;
			}
		}

		if (nextWaypoint >= waypoints.size())
		{
			reachedEnd = true;
		}
	}

	// ------------------------------------------------------------------- Enemy
	Enemy::Enemy(GameObject* owner, GameSession& session, EnemyType type, std::uint32_t id)
		: IComponent(owner), session(session), type(type), id(id)
	{
		session.RegisterEnemy(this);
	}

	Enemy::~Enemy()
	{
		session.UnregisterEnemy(this);
	}

	void Enemy::Start()
	{
		health = owner->GetComponent<Health>();
		follower = owner->GetComponent<PathFollower>();
		// The body is the sprite drawn on the enemy layer (the first one is the shadow).
		for (auto* drawable : owner->GetDrawables())
		{
			if (auto* sprite = dynamic_cast<SpriteRenderer*>(drawable); sprite && sprite->GetLayer() == Layer::Enemy)
			{
				body = sprite;
			}
		}
		if (body) baseColor = body->GetColor();
	}

	void Enemy::Update(float deltaTime)
	{
		if (!health) Start();
		if (finished) return;

		if (slowTimer > 0.f)
		{
			slowTimer -= deltaTime;
			if (slowTimer <= 0.f) slowFactor = 1.f;
		}
		if (follower) follower->SetSpeedMultiplier(slowFactor);

		flashTimer = std::max(0.f, flashTimer - deltaTime);
		if (body)
		{
			glm::vec4 color = baseColor;
			if (slowFactor < 1.f) color = glm::mix(color, glm::vec4(0.55f, 0.8f, 1.f, 1.f), 0.55f);
			if (flashTimer > 0.f) color = glm::mix(color, glm::vec4(1.f), 0.7f);
			body->SetColor(color);
		}

		if (follower && follower->HasReachedEnd())
		{
			finished = true;
			session.OnEnemyReachedBase(*this);
		}
	}

	void Enemy::TakeDamage(float amount)
	{
		if (finished || !health) return;
		health->TakeDamage(amount);
		flashTimer = 0.1f;
		if (health->IsDead())
		{
			finished = true;
			session.OnEnemyKilled(*this);
		}
	}

	void Enemy::ApplySlow(float factor, float duration)
	{
		if (factor >= 1.f || finished) return;
		slowFactor = std::min(slowFactor, factor);
		slowTimer = std::max(slowTimer, duration);
	}

	auto Enemy::GetPosition() const -> glm::vec2
	{
		return glm::vec2(owner->GetTransform().Position);
	}

	auto Enemy::GetProgress() const -> float
	{
		return follower ? follower->GetProgress() : 0.f;
	}

	// --------------------------------------------------------------- HealthBar
	void HealthBar::Start()
	{
		health = owner->GetComponent<Health>();
	}

	void HealthBar::Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const
	{
		if (!health || health->IsDead() || health->GetFraction() >= 1.f) return;

		const glm::vec2 center = glm::vec2(owner->GetTransform().Position) + glm::vec2(0.f, yOffset);
		const float fraction = health->GetFraction();
		const glm::vec4 fill = fraction > 0.5f ? glm::vec4(0.3f, 0.9f, 0.3f, 1.f)
			: fraction > 0.25f ? glm::vec4(0.95f, 0.8f, 0.2f, 1.f) : glm::vec4(0.95f, 0.25f, 0.2f, 1.f);

		renderer.draw_rect(center, { width + 2.f, 6.f }, { 0.f, 0.f, 0.f, 0.75f }, camera);
		renderer.draw_rect({ center.x - width * 0.5f * (1.f - fraction), center.y }, { width * fraction, 4.f }, fill, camera);
	}

	int HealthBar::GetLayer() const
	{
		return Layer::HealthBar;
	}

	// ------------------------------------------------------------------- Tower
	Tower::Tower(GameObject* owner, GameSession& session, TowerType type, TileCoord tile, SpriteRenderer* barrel)
		: IComponent(owner), session(session), type(type), tile(tile), barrel(barrel)
	{
	}

	auto Tower::FindTarget() const -> Enemy*
	{
		const glm::vec2 position(owner->GetTransform().Position);
		const float rangeSq = GetDef().range * GetDef().range;
		Enemy* best = nullptr;
		for (auto* enemy : session.GetEnemies())
		{
			if (!enemy->IsActive()) continue;
			const glm::vec2 delta = enemy->GetPosition() - position;
			if (glm::dot(delta, delta) > rangeSq) continue;
			// "First" targeting: the enemy closest to the base.
			if (!best || enemy->GetProgress() > best->GetProgress()) best = enemy;
		}
		return best;
	}

	void Tower::Update(float deltaTime)
	{
		cooldown = std::max(0.f, cooldown - deltaTime);
		recoil = std::max(0.f, recoil - deltaTime * 4.f);

		if (Enemy* target = FindTarget())
		{
			const glm::vec2 position(owner->GetTransform().Position);
			const glm::vec2 delta = target->GetPosition() - position;
			aimAngle = std::atan2(delta.y, delta.x);

			if (cooldown <= 0.f)
			{
				const glm::vec2 muzzle = position + glm::vec2(std::cos(aimAngle), std::sin(aimAngle)) * 26.f;
				session.SpawnProjectile(type, muzzle, *target);
				cooldown = GetDef().cooldown;
				recoil = 1.f;
			}
		}

		if (barrel)
		{
			barrel->SetLocalRotation(aimAngle);
			barrel->SetLocalOffset({ 14.f - recoil * 5.f, 0.f });
		}
	}

	// -------------------------------------------------------------- Projectile
	Projectile::Projectile(GameObject* owner, GameSession& session, TowerType sourceType, std::uint32_t targetId, glm::vec2 targetPosition)
		: IComponent(owner), session(session), sourceType(sourceType), targetId(targetId), aimPoint(targetPosition)
	{
	}

	void Projectile::Update(float deltaTime)
	{
		// Home in on the target while it is alive; otherwise continue to its last position.
		if (Enemy* target = session.FindEnemy(targetId); target && target->IsActive())
		{
			aimPoint = target->GetPosition();
		}

		auto& transform = owner->GetTransform();
		const glm::vec2 position(transform.Position);
		const glm::vec2 toTarget = aimPoint - position;
		const float distance = glm::length(toTarget);
		const float step = GetTowerDef(sourceType).projectileSpeed * deltaTime;

		if (distance <= step || distance < 1e-3f)
		{
			transform.Position = glm::vec3(aimPoint, 0.f);
			session.ResolveHit(sourceType, aimPoint, targetId);
			session.GetScene().RemoveGameObject(owner);
			return;
		}

		const glm::vec2 direction = toTarget / distance;
		transform.Position += glm::vec3(direction * step, 0.f);
		transform.Rotation = glm::angleAxis(std::atan2(direction.y, direction.x), glm::vec3(0.f, 0.f, 1.f));
	}
}
