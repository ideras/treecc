#include "literals.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	ptr<text> node = state.textCreate();
	std::cout << node->query << "\n";
	std::cout << separators(node.get()) << "\n";
	std::cout << raw(node.get()) << "\n";
	std::cout << empty_raw(node.get()).size() << " " << encoded(node.get()) << " " << ordinary(node.get()) << "\n";
}
