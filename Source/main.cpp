#include <iostream>
#include "Game.h"
#include "TestScene.h"

int main() {
	std::cout << "Elemental Game | by DGonzalez" << std::endl << std::endl;

	Game game(480, 480, "Elemental Game | DGonzalez");
	game.SetScene(std::make_unique<TestScene>());
	return game.Run() ? 0 : 1;
}