#include "glad/gl.h"
#include <vector>
#include "glm/gtc/type_ptr.hpp"
//#include "nlohmann/json.hpp"

#include "../Core/ResourceManager.hpp"
#include "../Core/GameObject.hpp"
#include "SpriteRenderer.hpp"
#include "Camera.hpp"
#include "Shader.hpp"


//REGISTER_COMPONENT(SpriteRenderer);

SpriteRenderer::SpriteRenderer(
	GameObject* owner,
	glm::vec3 spriteColor = glm::vec3(1.0f, 1.0f, 1.0f),
	glm::vec2 size = glm::vec2(1.0f, 1.0f))
	:
	IDrawableComponent(owner),
	texture(std::shared_ptr<Texture>()),
	color(spriteColor)
{
	InitRenderer();

	std::string string = "flat_shader";
	_shader = ResourceManager::Instance().Get<shader>(string);
	SetSize(size);
}

auto SpriteRenderer::Draw(const Camera& camera) const -> void
{
	if (_shader == nullptr)
	{
		return;
	}

	auto vao = texture ? texVao : flatVao;
	glBindVertexArray(vao);

	glUseProgram(_shader->get_id());
	if (texture)
	{
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture->GetId());
	}

	_shader->SetMatrix4("u_projection", glm::value_ptr(camera.GetProjectionMatrix()));
	_shader->SetMatrix4("u_view", glm::value_ptr(camera.GetViewMatrix()));
	_shader->SetMatrix4("u_transform", glm::value_ptr(owner->GetTransform().GetMatrix()));
	_shader->SetVector3f("u_color", color);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}



auto SpriteRenderer::SetTexture(std::shared_ptr<Texture> tex) -> void
{
	texture = tex;
	if (texture)
	{
		_shader->get_id();
		_shader = ResourceManager::Instance().Get<shader>("texture_shader");
		glUseProgram(_shader->get_id());
		_shader->SetInt("u_texture", 0);
	}
	else
	{
		_shader = ResourceManager::Instance().Get<shader>("flat_shader");
	}
}

auto SpriteRenderer::SetSize(glm::vec2 newSize) -> void
{
	size = newSize;
	owner->GetTransform().Scale = glm::vec3(size.x, size.y, 1.f);
}

auto SpriteRenderer::InitRenderer() -> void
{
	InitFlatColorShader();
	InitTextureShader();
}

auto SpriteRenderer::InitFlatColorShader() -> void
{
	std::vector<unsigned int> indices{ 0, 1, 2, 2, 0, 3 };
	std::vector<float> vertices{
		-0.5f, 0.5f,
		-0.5f, -0.5f,
		0.5f, -0.5f,
		0.5f, 0.5f,
	};

	unsigned int vbo, ebo;
	glGenVertexArrays(1, &flatVao);
	glGenBuffers(1, &vbo);
	glGenBuffers(1, &ebo);
	glBindVertexArray(flatVao);

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), &vertices[0], GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glBindVertexArray(0);
}
auto SpriteRenderer::InitTextureShader() -> void
{
	std::vector<unsigned int> indices{ 0, 1, 2, 2, 0, 3 };
	std::vector<float> vertices{
		-0.5f, 0.5f, 0.0f, 1.0f,
		-0.5f, -0.5f, 0.0f, 0.0f,
		0.5f, -0.5f, 1.0f, 0.0f,
		0.5f, 0.5f, 1.0f, 1.0f,
	};

	unsigned int vbo, ebo;
	glGenVertexArrays(1, &texVao);
	glGenBuffers(1, &vbo);
	glGenBuffers(1, &ebo);
	glBindVertexArray(texVao);

	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), &vertices[0], GL_STATIC_DRAW);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);

	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(0);
	glEnableVertexAttribArray(1);
	glBindVertexArray(0);
}