#include "ObjectHandler.h"
#include "Object.h"
/*
	If not written like this, the compiler will generate automatically the constructor and destructor on every file that includes ObjectHandler.h,
giving an error if that file doesn't have Object.h included. This prevents it, as it generates the constructor and destructor only here.
*/
ObjectHandler::ObjectHandler() = default;
ObjectHandler::~ObjectHandler() = default;

void ObjectHandler::SpawnPendingObjects() {
	// Add all the pending objects to the main vector
	for (auto& pending : m_pending) {
		m_objects.push_back(std::move(pending));
	}
	m_pending.clear();
}