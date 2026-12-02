#pragma once
#include <string_view>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <glm/glm.hpp>

// Owns an OpenGL shader program. The program is deleted in the destructor,
// so a shader is move-only. Share shaders through std::shared_ptr (see ResourceManager).
class [[nodiscard]] shader
{
public:
	shader() = default;
	~shader();
	shader(std::string_view v_path, std::string_view f_path);

	auto get_id() const noexcept -> uint32_t { return id; }
	auto IsValid() const noexcept -> bool { return id != 0; }
	auto bind() const noexcept -> void;
	auto clear() -> void;

	shader(const shader&) = delete;
	shader& operator=(const shader&) = delete;

	shader(shader&& rhs) noexcept;
	shader& operator=(shader&& rhs) noexcept;
	auto SetFloat(const std::string& name, float value) const -> void;
	auto SetInt(const std::string& name, int value) const -> void;
	auto SetBool(const std::string& name, bool value) const -> void;
	auto SetVector3f(const std::string& name, const glm::vec3 value) const -> void;
	auto SetVector4f(const std::string& name, const glm::vec4 value) const -> void;
	auto SetMatrix4(const std::string& name, const float* value) const -> void;

private:
	uint32_t id{ 0 };
	mutable std::unordered_map<std::string, int> uniformLocations; // cache: avoids a GL query per draw

	auto TryGetUniformLocation(const std::string& name, int* location) const -> bool;
	auto compile_shader(uint32_t shader, const char* source, const char* stage) const -> bool;
};
