#include <glad/gl.h>
#include "SDL3/SDL.h"

class Game
{
public:
	Game() {};
	~Game() {};
	void init();
	void run();
	void shutdown();

private:
	bool isRunning = true;
	SDL_Window* window = nullptr;
	SDL_GLContextState* glContext = nullptr;
};