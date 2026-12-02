#pragma once
#include <string>
#include <unordered_map>
#include <memory>
#include <cinttypes>
#include "SDL3/SDL_log.h"


class Texture;
class shader;

class ResourceManager
{
public:
	static auto& Instance()
	{
		static ResourceManager instance;
		return instance;
	}

	ResourceManager(const ResourceManager&) = delete;
	ResourceManager& operator=(const ResourceManager&) = delete;
	ResourceManager(ResourceManager&&) = delete;
	ResourceManager& operator=(ResourceManager&&) = delete;

	template<typename TResource, typename... TArgs>
	auto Load(const std::string& id, TArgs&&... args) -> bool;

	template<typename TResource>
	inline auto Get(const std::string& id) -> std::shared_ptr<TResource>;

	template<typename TResource>
	inline auto GetReferenceCount(const std::string& id) -> std::size_t;

	auto Clear() -> void;
	auto LogAllResourceReferenceCounts() const -> void;
private:
	ResourceManager() = default;

	template<typename TResource>
	auto GetCache() -> std::unordered_map<std::string, std::shared_ptr<TResource>>&;

	std::unordered_map<std::string, std::shared_ptr<Texture>> loadedTextures;
	std::unordered_map<std::string, std::shared_ptr<shader>> loadedShaders;
};

template<typename TResource, typename ...TArgs>
inline auto ResourceManager::Load(const std::string& id, TArgs && ...args) -> bool
{
	auto& cache = GetCache<TResource>();
	if (cache.contains(id))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "ResourceManager::Load request denied [%s]. Resource already exists.", id.c_str());
		return false;
	}

	auto resource = std::make_shared<TResource>(std::forward<TArgs>(args)...);
	cache.emplace(id, resource);
	SDL_Log("ResourceManager::Load request successful [%s].", id.c_str());
	return true;
}

template<typename TResource>
inline auto ResourceManager::Get(const std::string& id) -> std::shared_ptr<TResource>
{
	auto& cache = GetCache<TResource>();
	auto it = cache.find(id);
	if (it == cache.end())
	{
		return nullptr;
	}

	if (it->second)
	{
		return it->second;
	}

	return nullptr;
}

template<typename TResource>
inline auto ResourceManager::GetReferenceCount(const std::string& id) -> std::size_t
{
	auto& cache = GetCache<TResource>();
	auto it = cache.find(id);
	if (it != cache.end())
	{
		return it->second.use_count();
	}

	return 0;
}

inline auto ResourceManager::Clear() -> void
{
	loadedTextures.clear();
	loadedShaders.clear();
}

inline auto ResourceManager::LogAllResourceReferenceCounts() const -> void
{
	SDL_Log("ResourceManager::LogAllResourceReferenceCounts listing resource usage:");
	for (const auto& resource : loadedTextures)
	{
		auto& resourceName = resource.first;
		SDL_Log("%s reference count: %" PRIu64 "\n", resourceName.c_str(), ResourceManager::Instance().GetReferenceCount<Texture>(resourceName));
	}

	for (const auto& resource : loadedShaders)
	{
		auto& resourceName = resource.first;
		SDL_Log("%s reference count: %" PRIu64 "\n", resourceName.c_str(), ResourceManager::Instance().GetReferenceCount<shader>(resourceName));
	}
}

template<>
inline auto ResourceManager::GetCache()
-> std::unordered_map<std::string, std::shared_ptr<Texture>>&
{
	return loadedTextures;
}

template<>
inline auto ResourceManager::GetCache()
-> std::unordered_map<std::string, std::shared_ptr<shader>>&
{
	return loadedShaders;
}