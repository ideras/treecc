#include "no_locations.h"
#include <iostream>

template <class T>
auto has_location(const T *node) -> decltype(node->getLinenum(), true)
{
	return true;
}

static bool has_location(const void *)
{
	return false;
}

int main()
{
	YYNODESTATE state;
	ptr<empty> none = state.emptyCreate();
	ptr<intnum> number = state.intnumCreate(5);
	std::cout << none->getKindName() << " " << number->num << "\n";
	std::cout << (has_location(number.get()) ? "located" : "not located") << "\n";
}
