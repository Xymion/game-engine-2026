#pragma once
#include <string>
#include <vector>
#include <memory>
#include <type_traits>
#include "Transform.hpp"
#include "Component.hpp"

class Camera;

// An object in the game world: a name, a Transform and a list of owned components.
//
// Components are owned through std::unique_ptr and destroyed automatically together
// with the GameObject. AddComponent / GetComponent return non-owning raw pointers.
class GameObject
{
public:
	explicit GameObject(const std::string& name = "GameObject") : name(name) {}

	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	// Starts all components (once). Called automatically before the first Update.
	auto Start() -> void;
	inline auto IsStarted() const { return started; }
	// Updates every component of this object with the frame's delta time.
	auto Update(float deltaTime) -> void;
	auto Draw(const gep::renderer::renderer_2d& renderer, const Camera& camera) const -> void;

	inline auto& GetName() const { return name; }
	inline auto& GetTransform() { return transform; }
	inline auto& GetTransform() const { return transform; }
	inline auto IsActive() const { return active; }
	inline auto SetActive(bool isActive) { active = isActive; }
	inline auto& GetDrawables() const { return drawableComponents; }
	inline auto GetComponentCount() const { return components.size(); }

	// Creates a T(this, args...), attaches it and returns a non-owning pointer to it.
	template<typename T, typename ...TArgs>
	auto AddComponent(TArgs&& ...args) -> T*;

	// Returns the first component of type T (or derived from T), or nullptr if there is none.
	template<typename T>
	auto GetComponent() const -> T*;

private:
	std::string name;
	Transform transform;
	bool active = true;
	bool started = false;

	std::vector<std::unique_ptr<IComponent>> components;   // owning
	std::vector<IDrawableComponent*> drawableComponents;    // non-owning view into `components`
};

template<typename T, typename ...TArgs>
auto GameObject::AddComponent(TArgs&& ...args) -> T*
{
	static_assert(std::is_base_of_v<IComponent, T>, "T must be a component type inheriting from IComponent");

	auto component = std::make_unique<T>(this, std::forward<TArgs>(args)...);
	T* ptr = component.get();

	components.push_back(std::move(component));

	if constexpr (std::is_base_of_v<IDrawableComponent, T>)
	{
		drawableComponents.push_back(ptr);
	}

	// Components added to an object that is already running start immediately.
	if (started)
	{
		ptr->Start();
	}

	return ptr;
}

template<typename T>
auto GameObject::GetComponent() const -> T*
{
	static_assert(std::is_base_of_v<IComponent, T>, "T must be a component type inheriting from IComponent");

	for (const auto& component : components)
	{
		if (T* result = dynamic_cast<T*>(component.get()))
		{
			return result;
		}
	}

	return nullptr;
}
