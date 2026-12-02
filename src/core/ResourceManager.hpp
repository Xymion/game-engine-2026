#pragma once
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include "SDL3/SDL_log.h"
#include "../Renderer/Texture.hpp"
#include "../Renderer/Shader.hpp"

// Central place for loading and sharing engine resources (textures, shaders).
//
// * Resources are identified by a string id (for textures: the file path).
// * Load<T>(id, ...) returns the cached instance when the id is already loaded,
//   otherwise it creates the resource, validates it and caches it.
// * Resources are handed out as std::shared_ptr. The cache holds one reference,
//   every user holds another, so unloading an id or clearing the cache never
//   invalidates a resource that is still in use: its GL object is released when
//   the last user drops it (Texture / shader destructors free the GL handles).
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

	// Directory relative resource paths are resolved against (default: working directory).
	auto SetBasePath(const std::filesystem::path& path) -> void { basePath = path; }
	auto ResolvePath(const std::string& relativePath) const -> std::string
	{
		std::filesystem::path p(relativePath);
		return (p.is_absolute() || basePath.empty()) ? p.string() : (basePath / p).string();
	}

	// Returns the cached resource for `id`, or constructs one from `args` and caches it.
	// Returns nullptr (and logs an error) if the resource could not be created.
	template<typename TResource, typename... TArgs>
	auto Load(const std::string& id, TArgs&&... args) -> std::shared_ptr<TResource>;

	// Returns a previously loaded resource, or nullptr if `id` is not loaded.
	template<typename TResource>
	auto Get(const std::string& id) -> std::shared_ptr<TResource>;

	template<typename TResource>
	auto IsLoaded(const std::string& id) -> bool { return GetCache<TResource>().contains(id); }

	// Removes `id` from the cache. Users that still hold the resource keep it alive.
	template<typename TResource>
	auto Unload(const std::string& id) -> bool { return GetCache<TResource>().erase(id) > 0; }

	// Number of owners (cache + users) of a loaded resource, 0 if not loaded.
	template<typename TResource>
	auto GetReferenceCount(const std::string& id) -> long;

	// Convenience wrappers ------------------------------------------------------
	// Textures are identified by their path.
	auto LoadTexture(const std::string& path) -> std::shared_ptr<Texture>
	{
		return Load<Texture>(path, ResolvePath(path));
	}
	auto GetTexture(const std::string& path) -> std::shared_ptr<Texture> { return Get<Texture>(path); }

	// Shaders are identified by a name and built from a vertex + fragment source file.
	auto LoadShader(const std::string& name, const std::string& vertexPath, const std::string& fragmentPath) -> std::shared_ptr<shader>
	{
		return Load<shader>(name, ResolvePath(vertexPath), ResolvePath(fragmentPath));
	}
	auto GetShader(const std::string& name) -> std::shared_ptr<shader> { return Get<shader>(name); }

	// Drops cached resources nobody else is using.
	auto ReleaseUnused() -> std::size_t;
	// Drops every cache entry. Must be called while the GL context is still alive.
	auto Clear() -> void;
	auto LogAllResourceReferenceCounts() -> void;

private:
	ResourceManager() = default;

	template<typename TResource>
	using Cache = std::unordered_map<std::string, std::shared_ptr<TResource>>;

	template<typename TResource>
	auto GetCache() -> Cache<TResource>&;

	template<typename TResource>
	static auto ReleaseUnusedIn(Cache<TResource>& cache) -> std::size_t;

	std::filesystem::path basePath;
	Cache<Texture> loadedTextures;
	Cache<shader> loadedShaders;
};

template<>
inline auto ResourceManager::GetCache<Texture>() -> Cache<Texture>& { return loadedTextures; }

template<>
inline auto ResourceManager::GetCache<shader>() -> Cache<shader>& { return loadedShaders; }

template<typename TResource, typename ...TArgs>
inline auto ResourceManager::Load(const std::string& id, TArgs&& ...args) -> std::shared_ptr<TResource>
{
	auto& cache = GetCache<TResource>();
	if (auto it = cache.find(id); it != cache.end() && it->second)
	{
		return it->second; // reuse the already loaded instance
	}

	auto resource = std::make_shared<TResource>(std::forward<TArgs>(args)...);
	if (!resource->IsValid())
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "ResourceManager: failed to load resource [%s].", id.c_str());
		return nullptr;
	}

	cache[id] = resource;
	SDL_Log("ResourceManager: loaded [%s].", id.c_str());
	return resource;
}

template<typename TResource>
inline auto ResourceManager::Get(const std::string& id) -> std::shared_ptr<TResource>
{
	auto& cache = GetCache<TResource>();
	auto it = cache.find(id);
	return it != cache.end() ? it->second : nullptr;
}

template<typename TResource>
inline auto ResourceManager::GetReferenceCount(const std::string& id) -> long
{
	auto& cache = GetCache<TResource>();
	auto it = cache.find(id);
	return it != cache.end() ? it->second.use_count() : 0;
}

template<typename TResource>
inline auto ResourceManager::ReleaseUnusedIn(Cache<TResource>& cache) -> std::size_t
{
	return std::erase_if(cache, [](const auto& entry) { return entry.second.use_count() <= 1; });
}

inline auto ResourceManager::ReleaseUnused() -> std::size_t
{
	return ReleaseUnusedIn(loadedTextures) + ReleaseUnusedIn(loadedShaders);
}

inline auto ResourceManager::Clear() -> void
{
	auto warnInUse = [](const auto& cache, const char* kind)
	{
		for (const auto& [id, resource] : cache)
		{
			if (resource.use_count() > 1)
			{
				SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
					"ResourceManager::Clear: %s [%s] is still used by %ld owner(s); it stays alive until they release it.",
					kind, id.c_str(), resource.use_count() - 1);
			}
		}
	};
	warnInUse(loadedTextures, "texture");
	warnInUse(loadedShaders, "shader");
	loadedTextures.clear();
	loadedShaders.clear();
}

inline auto ResourceManager::LogAllResourceReferenceCounts() -> void
{
	SDL_Log("ResourceManager: resource usage (cache reference included):");
	for (const auto& [id, resource] : loadedTextures)
		SDL_Log("  texture [%s] references: %ld", id.c_str(), resource.use_count());
	for (const auto& [id, resource] : loadedShaders)
		SDL_Log("  shader  [%s] references: %ld", id.c_str(), resource.use_count());
}
