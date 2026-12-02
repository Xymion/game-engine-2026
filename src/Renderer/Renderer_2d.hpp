#pragma once
#include "shader.hpp"
#include "Texture.hpp"
#include <glm/gtc/type_ptr.hpp>
#include "Camera.hpp"
#include "../core/Transform.hpp"
class Camera;
class Transform;

namespace gep::renderer
{
	class [[nodiscard]] renderer_2d
	{
	public:
		renderer_2d();
		~renderer_2d();

		auto clear() const noexcept -> void;
		auto draw_quad(const Texture& texture,
			const Transform& transform,
			const Camera& camera) const -> void;

		renderer_2d(const renderer_2d&) = delete;
		renderer_2d(renderer_2d&&) = delete;
		renderer_2d operator=(const renderer_2d&) = delete;
		renderer_2d operator=(renderer_2d&&) = delete;

	private:
		uint32_t vao{ 0 }, vbo{ 0 }, ebo{ 0 };
		shader shader_program;
		Texture texture;

		auto init_quad() -> void;
	};
}