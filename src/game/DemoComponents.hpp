#pragma once
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include "../core/Component.hpp"
#include "../core/GameObject.hpp"
#include "../core/InputSystem.hpp"

// Small gameplay components used by the demo scene. They only touch the owner's
// Transform; rendering is handled by SpriteRenderer.

// Rotates the owner around the Z axis.
class Rotator : public IComponent
{
public:
	Rotator(GameObject* owner, float degreesPerSecond) : IComponent(owner), speed(degreesPerSecond) {}

	void Update(float deltaTime) override
	{
		auto& rotation = owner->GetTransform().Rotation;
		rotation = glm::angleAxis(glm::radians(speed * deltaTime), glm::vec3(0.f, 0.f, 1.f)) * rotation;
	}

private:
	float speed;
};

// Oscillates the owner's Transform scale (demonstrates that scale affects sprite size).
class ScalePulse : public IComponent
{
public:
	ScalePulse(GameObject* owner, float amplitude, float frequency, float phase = 0.f)
		: IComponent(owner), amplitude(amplitude), frequency(frequency), time(phase) {}

	void Update(float deltaTime) override
	{
		time += deltaTime;
		float s = 1.0f + amplitude * std::sin(time * frequency * 6.2831853f);
		owner->GetTransform().Scale = glm::vec3(s, s, 1.f);
	}

private:
	float amplitude;
	float frequency;
	float time;
};

// Moves the owner back and forth along X.
class Patrol : public IComponent
{
public:
	Patrol(GameObject* owner, float distance, float speed) : IComponent(owner), distance(distance), speed(speed) {}

	void Start() override { origin = owner->GetTransform().Position.x; }

	void Update(float deltaTime) override
	{
		time += deltaTime;
		owner->GetTransform().Position.x = origin + distance * std::sin(time * speed);
	}

private:
	float distance;
	float speed;
	float origin = 0.f;
	float time = 0.f;
};

// WASD movement driven by the InputManager.
class PlayerController : public IComponent
{
public:
	PlayerController(GameObject* owner, float unitsPerSecond) : IComponent(owner), speed(unitsPerSecond) {}

	void Update(float deltaTime) override
	{
		const auto& input = InputManager::Instance();
		glm::vec2 direction{ 0.f };
		if (input.IsKeyPressed(SDLK_W)) direction.y += 1.f;
		if (input.IsKeyPressed(SDLK_S)) direction.y -= 1.f;
		if (input.IsKeyPressed(SDLK_A)) direction.x -= 1.f;
		if (input.IsKeyPressed(SDLK_D)) direction.x += 1.f;
		if (direction != glm::vec2(0.f))
		{
			direction = glm::normalize(direction) * speed * deltaTime;
			owner->GetTransform().Position += glm::vec3(direction, 0.f);
		}
	}

private:
	float speed;
};
