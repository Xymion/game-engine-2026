#include "game.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include "SDL3_image/SDL_image.h"
#include "core/InputSystem.hpp"
#include "core/Time.hpp"
#include "core/ResourceManager.hpp"
#include "Renderer/Renderer_2d.hpp"
#include "game/ComponentDemo.hpp"
#include "td/TowerDefenseGame.hpp"

Game::Game() = default;
Game::~Game() = default;

bool Game::init()
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_Init failed: %s", SDL_GetError());
		return false;
	}
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
	window = SDL_CreateWindow("Tower Defense", static_cast<int>(LogicalWidth), static_cast<int>(LogicalHeight),
		SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
	if (!window)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_CreateWindow failed: %s", SDL_GetError());
		return false;
	}

	glContext = SDL_GL_CreateContext(window);
	if (!glContext)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL_GL_CreateContext failed: %s", SDL_GetError());
		return false;
	}
	if (gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress) == 0)
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Failed to load OpenGL functions");
		return false;
	}
	SDL_GL_SetSwapInterval(1);

	// Assets are copied next to the executable by the build. Fall back to the working
	// directory when the executable is run from somewhere without an assets folder.
	if (const char* basePath = SDL_GetBasePath())
	{
		if (std::filesystem::exists(std::filesystem::path(basePath) / "assets"))
		{
			ResourceManager::Instance().SetBasePath(basePath);
		}
	}

	renderer = std::make_unique<gep::renderer::renderer_2d>();
	if (!renderer->is_valid())
	{
		SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "Renderer initialization failed");
		return false;
	}
	renderer->set_clear_color({ 0.f, 0.f, 0.f, 1.f });

	int width = 0, height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	onResize(width, height);

	// Self-check of the GameObject / component API from the earlier assignment (logs only).
	RunComponentSystemDemo();

	game = std::make_unique<td::TowerDefenseGame>();
	SDL_Log("Tower Defense started. Controls: 1-3/click select tower, LMB build, RMB sell/cancel,");
	SDL_Log("  SPACE start next wave, F game speed, P pause, R restart, ESC cancel/quit.");
	return true;
}

void Game::onResize(int pixelWidth, int pixelHeight)
{
	if (pixelWidth <= 0 || pixelHeight <= 0)
	{
		return;
	}
	// Fit the 16:9 logical screen into the window, adding black bars where needed.
	const float scale = std::min(pixelWidth / LogicalWidth, pixelHeight / LogicalHeight);
	const int w = static_cast<int>(LogicalWidth * scale);
	const int h = static_cast<int>(LogicalHeight * scale);
	viewport = { (pixelWidth - w) / 2, (pixelHeight - h) / 2, w, h };
}

glm::vec2 Game::windowToWorld(glm::vec2 windowPosition) const
{
	// Window coordinates -> pixels (HiDPI) -> viewport-relative [0,1] -> world (camera at origin, y up).
	int windowW = 1, windowH = 1, pixelW = 1, pixelH = 1;
	SDL_GetWindowSize(window, &windowW, &windowH);
	SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH);
	const glm::vec2 pixel = windowPosition * glm::vec2(pixelW / float(windowW), pixelH / float(windowH));

	// GL viewport origin is bottom-left; window coordinates start at the top-left.
	const float viewportTop = static_cast<float>(pixelH - (viewport.y + viewport.w));
	const glm::vec2 normalized{
		(pixel.x - viewport.x) / static_cast<float>(viewport.z),
		(pixel.y - viewportTop) / static_cast<float>(viewport.w) };
	return { (normalized.x - 0.5f) * LogicalWidth, (0.5f - normalized.y) * LogicalHeight };
}

void Game::saveScreenshot(const char* path) const
{
	int w = 0, h = 0;
	SDL_GetWindowSizeInPixels(window, &w, &h);
	if (SDL_Surface* shot = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32))
	{
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, shot->pixels);
		SDL_FlipSurface(shot, SDL_FLIP_VERTICAL);
		SDL_SaveBMP(shot, path);
		SDL_DestroySurface(shot);
	}
}

void Game::run()
{
	// Optional automation hooks (used for headless verification, see README):
	//   GEP_MAX_FRAMES=<n>       quit after n frames
	//   GEP_SCREENSHOT=<file>    save the last frame as a BMP before quitting
	//   GEP_FIXED_DT=<seconds>   use a fixed time step instead of the real frame time
	//   GEP_MOUSE=<x>,<y>        pretend the cursor is at this window position
	const char* maxFramesEnv = std::getenv("GEP_MAX_FRAMES");
	const long maxFrames = maxFramesEnv ? std::strtol(maxFramesEnv, nullptr, 10) : -1;
	const char* screenshotPath = std::getenv("GEP_SCREENSHOT");
	const char* fixedDtEnv = std::getenv("GEP_FIXED_DT");
	const float fixedDt = fixedDtEnv ? std::strtof(fixedDtEnv, nullptr) : 0.f;
	const char* mouseEnv = std::getenv("GEP_MOUSE");
	long frame = 0;

	while (isRunning && game && renderer)
	{
		Time::Instance().Update();
		const float deltaTime = fixedDt > 0.f ? fixedDt : Time::Instance().GetDeltaTime();

		InputManager::Instance().Update();
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			InputManager::Instance().ProcessEvent(event);

			if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
			{
				onResize(event.window.data1, event.window.data2);
			}
			if (event.type == SDL_EVENT_QUIT)
			{
				isRunning = false;
			}
			if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && !event.key.repeat)
			{
				// ESC first cancels the current selection; pressed again it quits.
				if (!game->HandleEscape())
				{
					isRunning = false;
				}
			}
		}

		glm::vec2 mouse = InputManager::Instance().GetMousePosition();
		if (mouseEnv)
		{
			std::sscanf(mouseEnv, "%f,%f", &mouse.x, &mouse.y);
		}
		game->Update(deltaTime, windowToWorld(mouse));

		int pixelW = 0, pixelH = 0;
		SDL_GetWindowSizeInPixels(window, &pixelW, &pixelH);
		renderer->set_viewport(pixelW, pixelH);
		renderer->clear(); // black letterbox bars
		renderer->set_viewport_rect(viewport.x, viewport.y, viewport.z, viewport.w);
		game->Draw(*renderer);

		++frame;
		if (maxFrames > 0 && frame >= maxFrames)
		{
			if (screenshotPath)
			{
				saveScreenshot(screenshotPath);
			}
			isRunning = false;
		}

		SDL_GL_SwapWindow(window);
	}
}

void Game::shutdown()
{
	// Destroy everything that owns GL objects while the context is still current:
	// game (scene: sprites hold textures) -> renderer (shader/white texture) -> resource cache.
	game.reset();
	renderer.reset();
	ResourceManager::Instance().Clear();

	if (glContext)
	{
		SDL_GL_DestroyContext(glContext);
		glContext = nullptr;
	}
	if (window)
	{
		SDL_DestroyWindow(window);
		window = nullptr;
	}
	SDL_Quit();
}
