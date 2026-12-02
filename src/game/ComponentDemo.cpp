#include "ComponentDemo.hpp"
#include <SDL3/SDL_log.h>
#include "../core/GameObject.hpp"
#include "../Renderer/SpriteRenderer.hpp"
#include "DemoComponents.hpp"
#include "TestComponent.hpp"

namespace
{
	int failures = 0;

	void Check(bool condition, const char* description)
	{
		if (condition)
		{
			SDL_Log("  [PASS] %s", description);
		}
		else
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "  [FAIL] %s", description);
			++failures;
		}
	}
}

bool RunComponentSystemDemo()
{
	failures = 0;
	SDL_Log("Component system demo:");
	const int liveBefore = TestComponent::liveInstances;
	{
		GameObject gameObject("ComponentDemoObject");

		// Retrieving a component that has not been added returns nullptr.
		Check(gameObject.GetComponent<TestComponent>() == nullptr, "GetComponent returns nullptr before the component is added");

		// AddComponent creates the component, passes the owner and returns a non-owning pointer.
		auto* component = gameObject.AddComponent<TestComponent>();
		Check(component != nullptr, "AddComponent<TestComponent>() returns the new component");
		Check(component->GetOwner() == &gameObject, "Component knows its owning GameObject");

		// GetComponent retrieves the same instance by type.
		auto* retrieved = gameObject.GetComponent<TestComponent>();
		Check(retrieved == component, "GetComponent<TestComponent>() returns the same instance");

		// Several components of different types on the same GameObject.
		auto* health = gameObject.AddComponent<HealthComponent>(100);
		auto* rotator = gameObject.AddComponent<Rotator>(90.f);
		Check(gameObject.GetComponentCount() == 3, "GameObject owns three components");
		Check(gameObject.GetComponent<HealthComponent>() == health, "GetComponent<HealthComponent>() finds the health component");
		Check(gameObject.GetComponent<Rotator>() == rotator, "GetComponent<Rotator>() finds the rotator component");
		Check(gameObject.GetComponent<SpriteRenderer>() == nullptr, "GetComponent<SpriteRenderer>() returns nullptr (not attached)");

		// Updating the GameObject updates all of its components.
		const float deltaTime = 0.5f;
		gameObject.Update(deltaTime);
		gameObject.Update(deltaTime);
		Check(component->GetUpdateCount() == 2, "TestComponent::Update was called twice through GameObject::Update");
		Check(component->GetAccumulatedTime() == 1.0f, "TestComponent received the delta time");
		Check(gameObject.GetTransform().Rotation != glm::quat(1.f, 0.f, 0.f, 0.f), "Rotator updated the owner's Transform");

		health->TakeDamage(10);
		gameObject.Update(1.0f);
		Check(health->GetHealth() == 91, "HealthComponent regenerated during GameObject::Update");

		Check(TestComponent::liveInstances == liveBefore + 1, "TestComponent is alive while its GameObject exists");
	}
	// The GameObject went out of scope: its unique_ptr-owned components were destroyed with it.
	Check(TestComponent::liveInstances == liveBefore, "Components are destroyed automatically with their GameObject");

	SDL_Log("Component system demo finished: %s", failures == 0 ? "all checks passed" : "SOME CHECKS FAILED");
	return failures == 0;
}
