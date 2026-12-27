#include "shared_children.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	ptr<expression> child = state.leafCreate();
	ptr<pair> parent = state.pairCreate(child, child);
	std::cout << (parent->first == parent->second) << " " << child.use_count() << "\n";
	parent.reset();
	std::cout << child->getKindName() << " " << child.use_count() << "\n";
}
