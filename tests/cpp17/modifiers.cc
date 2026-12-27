#include "modifiers.h"
#include <iostream>

static void update(const modified &node)
{
	node.cache += 1;
	node.position = nullptr;
	node.pair[1] = 6;
	node.lazy = std::make_unique<int>(7);
	node.hits += 1;
}

int main()
{
	YYNODESTATE state;
	int target = 0;
	ptr<modified> node = state.modifiedCreate({{1, 2}}, state.leafCreate(), nullptr, std::make_unique<int>(8), 4, &target, {{5, 5}}, nullptr);
	std::cout << node->remainder.size() << " " << node->child->getKindName() << " " << *node->rooted << "\n";
	std::cout << node->cache << " " << (node->position == &target) << "\n";
	update(*node);
	std::cout << node->cache << (node->position == nullptr) << node->pair[1] << *node->lazy << node->hits << "\n";
}
