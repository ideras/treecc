#include "prefixes.h"
#include <iostream>

int main()
{
	calc_state state;
	state.setLocation("input", 3);
	ptr<expression> number = state.intnumCreate(5);
	std::cout << evaluate(number.get()) << " " << number->as<intnum>()->num << " " << number->getLinenum() << "\n";
}
