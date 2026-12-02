#include "game.hpp"
#include "SDL3_image/SDL_image.h"
#include "core/InputSystem.hpp"
#include "core/Time.hpp"
#include "Renderer/Shader.hpp"
#include "Renderer/Renderer_2d.hpp"
#include "Renderer/Camera.hpp"
#include "core/Transform.hpp"


void Game::init() 
{
	SDL_Init(SDL_INIT_VIDEO);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
	window = SDL_CreateWindow("Engine", 640, 480, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);

	glContext = SDL_GL_CreateContext(window);
	auto version = gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress);
}

void Game::run()
{
	auto* windowSurface = SDL_GetWindowSurface(window);

	auto* format = SDL_GetPixelFormatDetails(windowSurface->format);
	//auto fillColor = SDL_MapRGB(format, nullptr, 255, 90, 120);

	//auto* img = IMG_Load("assets/awesomeface.png");
	//SDL_Rect destinationRect((windowSurface->w - img->w) * 0.5f);
	int speed = 15;
	auto* renderer = new gep::renderer::renderer_2d;
	
	
	int currentPolygonMode = GL_FILL;
	Texture texture1("assets/awesomeface.png");
	Texture texture2("assets/awesomeface.png");

	Transform transform1;
	Transform transform2;

	transform1.Position.x = -1.0f;
	transform2.Position.x = 1.0f;
	Camera camera = Camera::DefaultCamera();
	
	while (isRunning) {
		Time::Instance().Update();
		SDL_Event event;
		InputManager::Instance().Update();
		
		while (SDL_PollEvent(&event))
		{
			InputManager::Instance().ProcessEvent(event); 

			if (event.type == SDL_EVENT_WINDOW_RESIZED)
			{
				auto width = event.window.data1;
				auto height = event.window.data2;
				windowSurface = SDL_GetWindowSurface(window);
			}
			if (event.type == SDL_EVENT_QUIT || event.key.key == SDLK_ESCAPE)
			{
				isRunning = false;
			}
			if (event.type == SDL_EVENT_KEY_DOWN || event.key.key == SDLK_W) 
			{
				//fillColor = SDL_MapRGB(format, nullptr, 255, 0, 0);
				//destinationRect.y -= speed;
			}
			if (event.type == SDL_EVENT_KEY_DOWN || event.key.key == SDLK_S)
			{
				//fillColor = SDL_MapRGB(format, nullptr, 0, 255, 0);
				//destinationRect.y += speed;
			}
			if (event.type == SDL_EVENT_KEY_DOWN || event.key.key == SDLK_A)
			{
				//fillColor = SDL_MapRGB(format, nullptr, 255, 255, 0);
				//destinationRect.x -= speed;
			}
			if (event.type == SDL_EVENT_KEY_DOWN || event.key.key == SDLK_D)
			{
				//fillColor = SDL_MapRGB(format, nullptr, 0, 0, 255);
				//destinationRect.x += speed;
			}
		}
	//	SDL_FillSurfaceRect(windowSurface, nullptr, fillColor);
		//SDL_BlitSurface(img, nullptr, windowSurface, &destinationRect);
		renderer->clear();

		//Draws only black things for some reason :(
		renderer->draw_quad(texture1, transform1, camera);
		renderer->draw_quad(texture2, transform2, camera);
		SDL_GL_SwapWindow(window);
		
	}
	//SDL_DestroySurface(img);
}

	void Game::shutdown() 
	{
		SDL_DestroyWindow(window);
		SDL_Quit();
	}