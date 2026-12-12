#pragma once
#include <memory>

class Scene {
public:
	// This virtual destructor prevents that the base class destructor isn't deleted when a sub-class calls its destructor
	virtual ~Scene() = default;

	// Make the implementation of these virtual methods obligated on sub-classes
	virtual bool Start() = 0;
	virtual void Update(float deltaTime) = 0;
	virtual void Render() = 0;

	// Method to overdrive when the code wants to change scenes
	virtual std::unique_ptr<Scene> NextScene() { return nullptr; }
};