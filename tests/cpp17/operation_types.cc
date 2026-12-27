#include "operation_types.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	ptr<expression> number = state.intnumCreate(3);
	std::cout << number->to_string() << " " << *Evaluator::value(number.get()) << "\n";

	std::map<int, int> env = {{1, 1}};
	std::map<int, int> table = Evaluator::table(number.get(), env, "four", "fives");
	std::cout << table.size() << table.at(3) << env.at(3) << "\n";

	adopt(number.get(), state.intnumCreate(10), 4U);
	std::cout << number->to_string() << " " << paint(color::red) << "\n";

	int product = 0;
	each(number.get(), [&product](int a, int b) { product = a * b; });
	std::cout << product << "\n";
}
