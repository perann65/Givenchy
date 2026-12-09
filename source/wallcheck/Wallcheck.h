#pragma once
#include <vector>
#include "aabb.h"
#include "../Engine/CheatEntry.hpp"

class Wallcheck final {
public:
	Wallcheck();
	~Wallcheck() = default;

	bool cacheWorkspace();

	void findValidParts(std::vector<Engine::Instance> instances, std::vector<Engine::Instance>& validParts, std::uint32_t depth);
	bool isVisible(const Engine::Vector3& origin, const Engine::Vector3& target);

	const std::vector<Engine::Instance>& getParts();
	const std::vector<RBX::OBB>& getObstacles();
private:
	std::vector<Engine::Instance> parts;
	std::vector<RBX::OBB> obstacles;
};