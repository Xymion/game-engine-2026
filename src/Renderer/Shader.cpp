#include "Shader.hpp"
#include "../core/FileLoader.hpp"
#include <glad/gl.h>
#include <optional>
#include <utility>
#include <SDL3/SDL_log.h>

shader::shader(std::string_view v_path, std::string_view f_path)
{
	auto vertex_source = gep::core::load_text_file(v_path);
	auto frag_source = gep::core::load_text_file(f_path);
	if (!vertex_source.has_value() || !frag_source.has_value())
	{
		SDL_LogError(SDL_LOG_CATEGORY_GPU, "Shader creation failed: could not read '%.*s' / '%.*s'",
			(int)v_path.size(), v_path.data(), (int)f_path.size(), f_path.data());
		return;
	}

	uint32_t vertexShader = glCreateShader(GL_VERTEX_SHADER);
	uint32_t fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	bool compiled = compile_shader(vertexShader, vertex_source->c_str(), "Vertex");
	compiled = compile_shader(fragmentShader, frag_source->c_str(), "Fragment") && compiled;

	if (compiled)
	{
		id = glCreateProgram();
		glAttachShader(id, vertexShader);
		glAttachShader(id, fragmentShader);
		glLinkProgram(id);

		int32_t status = 0;
		glGetProgramiv(id, GL_LINK_STATUS, &status);
		if (status == 0)
		{
			int32_t log_length = 0;
			glGetProgramiv(id, GL_INFO_LOG_LENGTH, &log_length);
			std::string log(static_cast<std::size_t>(log_length > 0 ? log_length : 1), ' ');
			glGetProgramInfoLog(id, log_length, nullptr, log.data());
			SDL_LogError(SDL_LOG_CATEGORY_GPU, "Shader program linking failed: %s", log.c_str());
			clear();
		}
	}

	glDeleteShader(vertexShader);
	glDeleteShader(fragmentShader);
}

shader::~shader()
{
	clear();
}

auto shader::bind() const noexcept -> void
{
	glUseProgram(id);
}

auto shader::clear() -> void
{
	if (id != 0)
	{
		glDeleteProgram(id);
		id = 0;
	}
	uniformLocations.clear();
}

auto shader::SetFloat(const std::string& name, float value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniform1f(location, value);
}

auto shader::SetInt(const std::string& name, int value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniform1i(location, value);
}

auto shader::SetBool(const std::string& name, bool value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniform1i(location, value);
}

auto shader::SetVector3f(const std::string& name, const glm::vec3 value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniform3f(location, value.x, value.y, value.z);
}

auto shader::SetVector4f(const std::string& name, const glm::vec4 value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniform4f(location, value.x, value.y, value.z, value.w);
}

auto shader::SetMatrix4(const std::string& name, const float* value) const -> void
{
	auto location = -1;
	if (TryGetUniformLocation(name, &location))
		glUniformMatrix4fv(location, 1, GL_FALSE, value);
}

auto shader::TryGetUniformLocation(const std::string& name, int* location) const -> bool
{
	auto it = uniformLocations.find(name);
	if (it == uniformLocations.end())
	{
		it = uniformLocations.emplace(name, glGetUniformLocation(id, name.c_str())).first;
	}
	*location = it->second;
	return *location >= 0;
}

shader::shader(shader&& rhs) noexcept
	: id(std::exchange(rhs.id, 0)),
	uniformLocations(std::move(rhs.uniformLocations))
{
}

shader& shader::operator=(shader&& rhs) noexcept
{
	if (this != &rhs)
	{
		clear();
		id = std::exchange(rhs.id, 0);
		uniformLocations = std::move(rhs.uniformLocations);
	}
	return *this;
}

auto shader::compile_shader(uint32_t shader, const char* source, const char* stage) const -> bool
{
	glShaderSource(shader, 1, &source, nullptr);
	glCompileShader(shader);

	int32_t status = 0;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
	if (status != 0)
	{
		return true;
	}

	int32_t log_length = 0;
	glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);
	std::string log(static_cast<std::size_t>(log_length > 0 ? log_length : 1), ' ');
	glGetShaderInfoLog(shader, log_length, nullptr, log.data());
	SDL_LogError(SDL_LOG_CATEGORY_GPU, "%s shader compile failed: %s", stage, log.c_str());
	return false;
}
