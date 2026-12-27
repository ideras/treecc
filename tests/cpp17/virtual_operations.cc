#include "virtual_operations.h"
#include <iostream>

static void print_value(const std::optional<int> &value)
{
	std::cout << (value ? std::to_string(*value) : "unknown") << "\n";
}

int main()
{
	YYNODESTATE state;
	ptr<binary> sum = state.plusCreate(state.variableCreate("x"), state.minusCreate(state.intnumCreate(7), state.variableCreate("y")));
	std::cout << sum->to_string() << "\n";

	environment names = {{"x", 0}};
	print_value(sum->value(names));
	print_value(sum->left->value(names));
	print_value(sum->right->as<binary>()->right->value(names));

	std::vector<std::string> found;
	sum->collect(found);
	std::cout << found.size() << " " << found[0] << found[1] << "\n";
	std::cout << sum->commutes() << sum->right->as<binary>()->commutes() << "\n";

	ptr<expression> old = sum->put_left(state.intnumCreate(5), 0);
	std::cout << old->to_string() << " replaced in " << sum->to_string() << "\n";
	std::cout << old->put_left(std::move(sum), 0)->to_string() << "\n";
}
