#include "game.hpp"
#include <cstdlib>
#include <filesystem>
#include <string>
#include <glm/glm.hpp>
#include "SDL3_image/SDL_image.h"
#include "core/InputSystem.hpp"
#include "core/Time.hpp"
#include "core/ResourceManager.hpp"
#include "core/Scene.hpp"
#include "core/GameObject.hpp"
#include "Renderer/Renderer_2d.hpp"
#include "Renderer/SpriteRenderer.hpp"
#include "Renderer/Camera.hpp"
#include "game/DemoComponents.hpp"
#include "game/TestComponent.hpp"
#include "game/ComponentDemo.hpp"

namespace
{
	constexpr const char* FaceTexture = "assets/awesomeface.png";
}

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
	window = SDL_CreateWindow("Engine", 640, 480, SDL_WINDOW_RESIZABLE | SDL_WINDOW_OPENGL);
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

	scene = std::make_unique<Scene>("Demo");
	int width = 0, height = 0;
	SDL_GetWindowSizeInPixels(window, &width, &height);
	onResize(width, height);

	RunComponentSystemDemo();
	buildDemoScene();
	return true;
}

void Game::buildDemoScene()
{
	auto& resources = ResourceManager::Instance();

	// Background: untextured, lowest layer. Added first, but layer decides draw order anyway.
	{
		auto* background = scene->CreateGameObject("Background");
		background->AddComponent<SpriteRenderer>(glm::vec4(0.18f, 0.22f, 0.35f, 1.0f), glm::vec2(600.f, 420.f), -10);
	}

	// Several faces sharing ONE texture instance loaded through the ResourceManager.
	auto faceTexture = resources.LoadTexture(FaceTexture);
	const glm::vec4 tints[] = {
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		{ 1.0f, 0.5f, 0.5f, 1.0f },
		{ 0.5f, 1.0f, 0.5f, 1.0f },
		{ 0.5f, 0.6f, 1.0f, 1.0f },
	};
	for (int i = 0; i < 4; ++i)
	{
		auto* face = scene->CreateGameObject("Face" + std::to_string(i));
		face->GetTransform().Position = glm::vec3(-210.f + 140.f * i, 120.f, 0.f);
		auto* sprite = face->AddComponent<SpriteRenderer>(tints[i], glm::vec2(90.f, 90.f), 0);
		sprite->SetTexture(faceTexture);
		face->AddComponent<Rotator>(45.f * (i + 1) * (i % 2 == 0 ? 1.f : -1.f));
	}

	// Untextured squares demonstrating layer ordering: the red square is created after the
	// yellow one but on a lower layer, so it is drawn behind it.
	{
		auto* yellow = scene->CreateGameObject("YellowSquare");
		yellow->GetTransform().Position = glm::vec3(-170.f, -60.f, 0.f);
		yellow->AddComponent<SpriteRenderer>(glm::vec4(1.0f, 0.85f, 0.2f, 1.0f), glm::vec2(110.f, 110.f), 2);
		yellow->AddComponent<Rotator>(20.f);

		auto* red = scene->CreateGameObject("RedSquare");
		red->GetTransform().Position = glm::vec3(-120.f, -100.f, 0.f);
		red->AddComponent<SpriteRenderer>(glm::vec4(0.9f, 0.2f, 0.25f, 1.0f), glm::vec2(110.f, 110.f), 1);

		auto* glass = scene->CreateGameObject("TranslucentSquare");
		glass->GetTransform().Position = glm::vec3(-90.f, -40.f, 0.f);
		glass->AddComponent<SpriteRenderer>(glm::vec4(0.3f, 0.9f, 1.0f, 0.5f), glm::vec2(80.f, 80.f), 3);
	}

	// Pulsing face: Transform scale multiplies the sprite size.
	{
		auto* pulse = scene->CreateGameObject("PulsingFace");
		pulse->GetTransform().Position = glm::vec3(170.f, -80.f, 0.f);
		auto* sprite = pulse->AddComponent<SpriteRenderer>(glm::vec4(1.0f), glm::vec2(100.f, 60.f), 0);
		sprite->SetTexture(FaceTexture); // same path -> same cached texture
		pulse->AddComponent<ScalePulse>(0.35f, 0.5f);
	}

	// Patrolling untextured bar.
	{
		auto* bar = scene->CreateGameObject("PatrolBar");
		bar->GetTransform().Position = glm::vec3(0.f, -175.f, 0.f);
		bar->AddComponent<SpriteRenderer>(glm::vec4(0.95f, 0.95f, 0.95f, 1.0f), glm::vec2(140.f, 16.f), 1);
		bar->AddComponent<Patrol>(200.f, 1.5f);
	}

	// Player (WASD), highest layer so it is always on top.
	{
		auto* player = scene->CreateGameObject("Player");
		auto* sprite = player->AddComponent<SpriteRenderer>(glm::vec4(1.0f, 1.0f, 0.6f, 1.0f), glm::vec2(64.f, 64.f), 10);
		sprite->SetTexture(resources.GetTexture(FaceTexture)); // retrieve previously loaded resource
		player->AddComponent<PlayerController>(220.f);
		player->AddComponent<TestComponent>("PlayerTest"); // updated every frame through the Scene
	}

	faceTexture.reset();

	SDL_Log("Demo scene '%s' created with %zu GameObjects.", scene->GetName().c_str(), scene->GetGameObjectCount());
	SDL_Log("Controls: WASD move player | Arrows move camera | Space spawn face | Backspace remove spawned face");
	SDL_Log("          T toggle player texture | L log resource reference counts | Esc quit");
	resources.LogAllResourceReferenceCounts();
}

void Game::spawnFace()
{
	auto* face = scene->CreateGameObject("Spawned" + std::to_string(spawnCounter));
	const float x = static_cast<float>((spawnCounter * 97) % 520) - 260.f;
	const float y = static_cast<float>((spawnCounter * 53) % 300) - 150.f;
	face->GetTransform().Position = glm::vec3(x, y, 0.f);
	auto* sprite = face->AddComponent<SpriteRenderer>(glm::vec4(1.0f, 1.0f, 1.0f, 0.85f), glm::vec2(48.f, 48.f), 5);
	sprite->SetTexture(FaceTexture); // reuses the cached texture, no duplicate load
	face->AddComponent<Rotator>(90.f);
	spawned.push_back(face);
	++spawnCounter;
	SDL_Log("Spawned %s (scene objects: %zu, '%s' references: %ld)", face->GetName().c_str(),
		scene->GetGameObjectCount(), FaceTexture, ResourceManager::Instance().GetReferenceCount<Texture>(FaceTexture));
}

void Game::handleDemoInput(float deltaTime)
{
	const auto& input = InputManager::Instance();

	if (input.IsKeyDown(SDLK_SPACE))
	{
		spawnFace();
	}
	if (input.IsKeyDown(SDLK_BACKSPACE) && !spawned.empty())
	{
		scene->RemoveGameObject(spawned.back());
		spawned.pop_back();
		SDL_Log("Removed spawned face (scene objects: %zu)", scene->GetGameObjectCount());
	}
	if (input.IsKeyDown(SDLK_T))
	{
		if (auto* player = scene->FindGameObject("Player"))
		{
			auto* sprite = player->GetComponent<SpriteRenderer>();
			if (sprite->HasTexture())
				sprite->RemoveTexture();
			else
				sprite->SetTexture(FaceTexture);
		}
	}
	if (input.IsKeyDown(SDLK_L))
	{
		ResourceManager::Instance().LogAllResourceReferenceCounts();
		if (auto* player = scene->FindGameObject("Player"))
		{
			if (auto* test = player->GetComponent<TestComponent>())
			{
				SDL_Log("Player '%s' TestComponent: %d updates, %.2f s", test->GetLabel().c_str(),
					test->GetUpdateCount(), test->GetAccumulatedTime());
			}
		}
	}

	glm::vec2 cameraMove{ 0.f };
	if (input.IsKeyPressed(SDLK_LEFT)) cameraMove.x -= 1.f;
	if (input.IsKeyPressed(SDLK_RIGHT)) cameraMove.x += 1.f;
	if (input.IsKeyPressed(SDLK_UP)) cameraMove.y += 1.f;
	if (input.IsKeyPressed(SDLK_DOWN)) cameraMove.y -= 1.f;
	auto& camera = scene->GetCamera();
	camera.SetPosition(camera.GetPosition() + cameraMove * 200.f * deltaTime);
}

void Game::onResize(int width, int height)
{
	if (width <= 0 || height <= 0)
	{
		return;
	}
	renderer->set_viewport(width, height);
	scene->OnWindowResize(static_cast<uint32_t>(width), static_cast<uint32_t>(height));
}

void Game::run()
{
	// Optional automation hooks (used for headless verification):
	//   GEP_MAX_FRAMES=<n>       quit after n frames
	//   GEP_SCREENSHOT=<file>    save the last frame as a BMP before quitting
	const char* maxFramesEnv = std::getenv("GEP_MAX_FRAMES");
	const long maxFrames = maxFramesEnv ? std::strtol(maxFramesEnv, nullptr, 10) : -1;
	const char* screenshotPath = std::getenv("GEP_SCREENSHOT");
	long frame = 0;

	while (isRunning && scene && renderer)
	{
		Time::Instance().Update();
		const float deltaTime = Time::Instance().GetDeltaTime();

		InputManager::Instance().Update();
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			InputManager::Instance().ProcessEvent(event);

			if (event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED)
			{
				onResize(event.window.data1, event.window.data2);
			}
			if (event.type == SDL_EVENT_QUIT ||
				(event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE))
			{
				isRunning = false;
			}
		}

		handleDemoInput(deltaTime);
		scene->Update(deltaTime);

		renderer->clear();
		scene->Draw(*renderer);

		++frame;
		if (maxFrames > 0 && frame >= maxFrames)
		{
			if (screenshotPath)
			{
				int w = 0, h = 0;
				SDL_GetWindowSizeInPixels(window, &w, &h);
				if (SDL_Surface* shot = SDL_CreateSurface(w, h, SDL_PIXELFORMAT_RGBA32))
				{
					glPixelStorei(GL_PACK_ALIGNMENT, 1);
					glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, shot->pixels);
					SDL_FlipSurface(shot, SDL_FLIP_VERTICAL);
					SDL_SaveBMP(shot, screenshotPath);
					SDL_DestroySurface(shot);
				}
			}
			isRunning = false;
		}

		SDL_GL_SwapWindow(window);
	}
}

void Game::shutdown()
{
	// Destroy everything that owns GL objects while the context is still current:
	// scene (sprites hold textures) -> renderer (holds shader/white texture) -> resource cache.
	if (scene)
	{
		if (auto* player = scene->FindGameObject("Player"))
		{
			if (auto* test = player->GetComponent<TestComponent>())
				SDL_Log("Player TestComponent was updated %d times by the Scene.", test->GetUpdateCount());
		}
	}
	spawned.clear();
	scene.reset();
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
