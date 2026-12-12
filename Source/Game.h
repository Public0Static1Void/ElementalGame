#pragma once
#include "Scene.h"
class Game {
public:
	Game(int width, int height, const char* name);
	~Game();

	// Avoid copies of the object
	Game(const Game&) = delete;
	Game& operator= (const Game&) = delete;

	void SetScene(std::unique_ptr<Scene> scene);
	bool Run();

private:
	std::unique_ptr<Scene> m_current_scene;
};