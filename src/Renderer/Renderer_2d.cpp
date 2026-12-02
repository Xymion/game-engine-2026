#include "renderer_2d.hpp"
#include <glad/gl.h>
#include <iostream>

namespace gep::renderer
{
	renderer_2d::renderer_2d()
	{
		shader_program = shader{ "assets/shaders/vertex.glsl", "assets/shaders/frag.glsl" };
		init_quad();
	}

	renderer_2d::~renderer_2d()
	{
		glDeleteVertexArrays(1, &vao);
		glDeleteBuffers(1, &vbo);
		glDeleteBuffers(1, &ebo);
		shader_program.clear();
	}

	auto renderer_2d::clear() const noexcept -> void
	{
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	}

	auto renderer_2d::draw_quad(const Texture& texture,
		const Transform& transform,
		const Camera& camera) const -> void
	{
		shader_program.bind();

		shader_program.SetMatrix4(
			"model",
			glm::value_ptr(transform.GetMatrix()));

		shader_program.SetMatrix4(
			"view",
			glm::value_ptr(camera.GetViewMatrix()));

		shader_program.SetMatrix4(
			"projection",
			glm::value_ptr(camera.GetProjectionMatrix()));

		shader_program.SetInt("texture0", 0);

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, texture.GetId());

		glBindVertexArray(vao);
		glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);

	}

	auto renderer_2d::init_quad() -> void
	{
		

	/*	
		/*
		glGenTextures(1, &texture);
		glBindTexture(GL_TEXTURE_2D, texture);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		
			*/
		texture = Texture("assets/awesomeface.png");
	/*	if (texture.GetId() != 0)
		{

			return;
		}*/
		//glGenerateMipmap(GL_TEXTURE_2D);
		//SDL_DestroySurface(rgba_file);

		float vertices[] = {
			// X     Y     U     V
			 0.5f,  0.5f, 1.0f, 1.0f, // top right
			 0.5f, -0.5f, 1.0f, 0.0f,// bottom right
			-0.5f, -0.5f, 0.0f, 0.0f, // bottom left
			-0.5f,  0.5f, 0.0f, 1.0f // top left 
		};

		uint32_t indices[] = {  // note that we start from 0!
			0, 1, 3,   // first triangle
			1, 2, 3    // second triangle
		};

		glGenVertexArrays(1, &vao);
		glBindVertexArray(vao);
		glGenBuffers(1, &vbo);
		glGenBuffers(1, &ebo);

		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

		uint32_t element_component_count = 2; // Vertex --> from 2 components
		uint32_t element_size = 4 * sizeof(float);
		uint32_t vertex_count = sizeof(vertices) / element_size;
		glVertexAttribPointer(0,
			element_component_count, GL_FLOAT, GL_FALSE, element_size, (void*)0);
		glEnableVertexAttribArray(0);

		glVertexAttribPointer(1,
			element_component_count, GL_FLOAT, GL_FALSE, element_size, (void*)(2 * sizeof(float)));
		glEnableVertexAttribArray(1);

	}
}