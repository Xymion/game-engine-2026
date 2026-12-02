#pragma once
#include <cstdint>
#include <memory>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shader.hpp"
#include "Texture.hpp"
#include "Camera.hpp"
#include "../core/Transform.hpp"

namespace gep::renderer
{
	// Draws textured / tinted unit quads (-0.5..0.5) with an orthographic camera.
	// The sprite shader and the default white texture are obtained through the ResourceManager.
	class [[nodiscard]] renderer_2d
	{
	public:
		static constexpr const char* SpriteShaderId = "sprite_shader";
		static constexpr const char* WhiteTextureId = "engine://white";

		renderer_2d();
		~renderer_2d();

		auto clear() const noexcept -> void;
		auto set_clear_color(const glm::vec4& color) noexcept -> void { clear_color = color; }
		auto set_viewport(int width, int height) const noexcept -> void;
		auto set_viewport_rect(int x, int y, int width, int height) const noexcept -> void;

		// Original API: draws `texture` with the given transform (untinted).
		auto draw_quad(const Texture& texture,
			const Transform& transform,
			const Camera& camera) const -> void;

		// Draws a quad with an arbitrary model matrix and tint color.
		// `texture == nullptr` draws an untextured (flat colored) quad using the white texture.
		auto draw_quad(const Texture* texture,
			const glm::mat4& model,
			const glm::vec4& tint,
			const Camera& camera) const -> void;

		// Convenience for UI / debug drawing: an untextured rectangle centered at `center`,
		// rotated by `rotation` radians around the Z axis.
		auto draw_rect(const glm::vec2& center,
			const glm::vec2& size,
			const glm::vec4& color,
			const Camera& camera,
			float rotation = 0.0f) const -> void;

		auto is_valid() const noexcept -> bool { return shader_program && white_texture; }

		renderer_2d(const renderer_2d&) = delete;
		renderer_2d(renderer_2d&&) = delete;
		renderer_2d& operator=(const renderer_2d&) = delete;
		renderer_2d& operator=(renderer_2d&&) = delete;

	private:
		uint32_t vao{ 0 }, vbo{ 0 }, ebo{ 0 };
		std::shared_ptr<shader> shader_program;
		std::shared_ptr<Texture> white_texture;
		glm::vec4 clear_color{ 0.1f, 0.1f, 0.12f, 1.0f };

		auto init_quad() -> void;
	};
}
