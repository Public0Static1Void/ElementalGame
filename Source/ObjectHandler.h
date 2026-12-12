#pragma once
#include <memory>
#include <vector>

class Object;

class ObjectHandler {
public:
	ObjectHandler();
	~ObjectHandler();

	// Spawn factory
	template<class T, class... Args>
	T& PrepareSpawn(Args&&... args) {
		auto obj = std::make_unique<T>(std::forward<Args>(args)...);
		T& ref = *obj; // Store the reference type by the object value
		obj->SetObjectId(next_id++);
			// Use move to transfer the ownership to the vector
		m_pending.push_back(std::move(obj));
		return ref;
	}

	void SpawnPendingObjects();

	const std::vector<std::unique_ptr<Object>>& GetObjects() { return m_objects; }

private:
	size_t next_id = 0;
	std::vector<std::unique_ptr<Object>> m_objects, m_pending;
};