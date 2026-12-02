#include "Renderer_2d.hpp"
#include "../core/ResourceManager.hpp"
#include <glad/gl.h>
#include <SDL3/SDL_log.h>
#include <glm/gtc/matrix_transform.hpp>

namespace gep::renderer
{
	renderer_2d::renderer_2d()
	{
		auto& resources = ResourceManager::Instance();
		shader_program = resources.LoadShader(SpriteShaderId, "assets/Shaders/vertex.glsl", "assets/Shaders/frag.glsl");

		const std::uint8_t white[4] = { 255, 255, 255, 255 };
		white_texture = resources.Load<Texture>(WhiteTextureId, 1, 1, white);

		if (shader_program)
		{
			shader_program->bind();
			shader_program->SetInt("texture0", 0);
		}
		else
		{
			SDL_LogError(SDL_LOG_CATEGORY_RENDER, "renderer_2d: sprite shader unavailable, nothing will be drawn");
		}

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		init_quad();
	}

	renderer_2d::~renderer_2d()
	{
		glDeleteVertexArrays(1, &vao);
		glDeleteBuffers(1, &vbo);
		glDeleteBuffers(1, &ebo);
		// shader_program / white_texture are shared resources: dropping our references here
		// lets the ResourceManager (or the last remaining user) release them.
	}

	auto renderer_2d::clear() const noexcept -> void
	{
		glClearColor(clear_color.r, clear_color.g, clear_color.b, clear_color.a);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	auto renderer_2d::set_viewport(int width, int height) const noexcept -> void
	{
		glViewport(0, 0, width, height);
	}

	auto renderer_2d::set_viewport_rect(int x, int y, int width, int height) const noexcept -> void
	{
		glViewport(x, y, width, height);
	}

	auto renderer_2d::draw_quad(const Texture& texture,
		const Transform& transform,
		const Camera& camera) const -> void
	{
		draw_quad(&texture, transform.GetMatrix(), glm::vec4(1.0f), camera);
	}

	auto renderer_2d::draw_quad(const Texture* texture,
		const glm::mat4& model,
		const glm::vec4& tint,
		const Camera& camera) const -> void
	{
		if (!is_valid())
		{
			return;
		}

		// Untextured quads sample the 1x1 white texture, so the shader needs no branching.
		const Texture* used = (texture && texture->IsValid()) ? texture : white_texture.get();

		shader_program->bind();
		shader_program->SetMatrix4("model", glm::value_ptr(model));
		shader_program->SetMatrix4("view", glm::value_ptr(camera.GetViewMatrix()));
		shader_program->SetMatrix4("projection", glm::value_ptr(camera.GetProjectionMatrix()));
		shader_program->SetVector4f("tint", tint);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, used->GetId());

		glBindVertexArray(vao);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
		glBindVertexArray(0);
	}

	auto renderer_2d::draw_rect(const glm::vec2& center,
		const glm::vec2& size,
		const glm::vec4& color,
		const Camera& camera,
		float rotation) const -> void
	{
		glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(center, 0.0f));
		if (rotation != 0.0f)
		{
			model = glm::rotate(model, rotation, glm::vec3(0.0f, 0.0f, 1.0f));
		}
		model = glm::scale(model, glm::vec3(size, 1.0f));
		draw_quad(nullptr, model, color, camera);
	}

	auto renderer_2d::init_quad() -> void
	{
		float vertices[] = {
			// X     Y     U     V
			 0.5f,  0.5f, 1.0f, 1.0f, // top right
			 0.5f, -0.5f, 1.0f, 0.0f, // bottom right
			-0.5f, -0.5f, 0.0f, 0.0f, // bottom left
			-0.5f,  0.5f, 0.0f, 1.0f  // top left
		};

		uint32_t indices[] = {
			0, 1, 3, // first triangle
			1, 2, 3  // second triangle
		};

		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glGenBuffers(1, &vbo);
		glGenBuffers(1, &ebo);

		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		const uint32_t component_count = 2;
		const uint32_t stride = 4 * sizeof(float);
		glVertexAttribPointer(0, component_count, GL_FLOAT, GL_FALSE, stride, (void*)0);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(1, component_count, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);

		glBindVertexArray(0);
	}
}
