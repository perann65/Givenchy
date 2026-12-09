#include "Wallcheck.h"
#include <iostream>
#include "../Engine/CheatEntry.hpp"
#include "AABB.h"
#include "../storage/Globals.hpp"
#include "../mem_module/memory.hpp"

Wallcheck::Wallcheck() {
}

void Wallcheck::findValidParts(std::vector<Engine::Instance> instances, std::vector<Engine::Instance>& validParts, std::uint32_t depth) {
	for (Engine::Instance child : instances) {
		std::string className = child.GetClass();
		std::string name = child.GetName();

		if (
			className == "BasePart" ||
			className == "Part" ||
			className == "MeshPart" ||
			className == "WedgePart"
			) {
			validParts.push_back(child);

			Engine::Vector3 center = child.GetCframeLOlz().position;
			Engine::Vector3 size = child.GetSize();
			Engine::CFrame cf = child.GetCframeLOlz();

			bool cancollide = mem::read<bool>(child.primitive() + 0x307 + 0x8);
			bool anchored = mem::read<bool>(child.primitive() + 0x307 + 0x2);

			if (!cancollide) continue;
			if (!anchored) continue;

			if (size.x > 500.0f || size.y > 500.0f || size.z > 500.0f ||
				size.x < 5.f || size.y < 5.f || size.z < 5.f) {
				continue;
			}

			RBX::OBB obb(center, size, cf);
			obstacles.push_back(obb);
		}
		else if (className == "Folder" || (className == "Model" && depth > 0)) {
			findValidParts(child.GetChildren(), validParts, depth + 1);
		}
	}
}

bool Wallcheck::cacheWorkspace() {
	std::shared_ptr<Engine::Instance> workspace = std::make_shared<Engine::Instance>(storage::workspace);
	if (!workspace->address) {
		return false;
	}

	std::vector<Engine::Instance> children = workspace->GetChildren();

	std::vector<Engine::Instance> validParts;
	findValidParts(children, validParts, 0);

	if (validParts.empty()) {
		return false;
	}

	for (Engine::Instance& part : validParts) {
		Engine::Vector3 position = part.GetPartPos();
		Engine::Vector3 size = part.GetSize();
		std::string name = part.GetName();
	}

	parts = validParts;
	return true;
}

bool Wallcheck::isVisible(const Engine::Vector3& origin, const Engine::Vector3& target) {
	Engine::Vector3 dir = (target - origin).unit();
	float distance = (target - origin).magnitude();

	const float maxOBBSize = 5.f;

	for (const RBX::OBB& box : getObstacles()) {
		float distToCenter = (box.center - origin).magnitude();
		if (distToCenter > distance + maxOBBSize) continue;

		if (box.intersectsRay(origin, dir, distance)) {
			return false; // occluded
		}
	}

	return true; // no obstacles
}

////////// don't allow our internal vectors to be mutated //////////
																  //
const std::vector<Engine::Instance>& Wallcheck::getParts() {        //
	return parts;                                                 //
}                                                                 //
																  //
const std::vector<RBX::OBB>& Wallcheck::getObstacles() {         //
	return obstacles;                                             //
}                                                                 //
																  //
////////////////////////////////////////////////////////////////////