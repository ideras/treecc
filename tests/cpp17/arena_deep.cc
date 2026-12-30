#include "arena_deep.h"
#include <iostream>

int main()
{
	{
		YYNODESTATE state;
		ptr<expression> chain = state.intnumCreate(0);
		for(int depth = 0; depth < 1000000; ++depth)
		{
			chain = state.negateCreate(std::move(chain));
		}
		std::cout << "built " << chain->getKindName() << "\n";
	}
	std::cout << "destroyed\n";
}
