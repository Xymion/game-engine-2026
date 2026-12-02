//src
#include "game.hpp"

int main() {
	auto game = Game();
	game.init();
	game.run();
	game.shutdown();
	return 0;
}