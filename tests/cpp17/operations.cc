#include "operations.h"
#include "foreign.h"
#include "print_error.h"

int main()
{
	YYNODESTATE state;
	ptr<expression> product = state.timesCreate(state.intnumCreate(3), state.intnumCreate(4));
	ptr<expression> sum = state.plusCreate(state.intnumCreate(2), std::move(product));
	ptr<expression> root = state.assignCreate("x", std::move(sum));
	std::cout << to_string(root.get()) << "\n";

	environment variables;
	std::cout << Evaluator::evaluate(root.get(), variables) << " " << variables["x"] << "\n";
	expression *value = root->as<assign>()->value.get();
	std::cout << Evaluator::constant(value).has_value() << " " << *Evaluator::constant(value->as<binary>()->left.get()) << "\n";

	ptr<expression> old = replace_right(value, root, state.intnumCreate(9), 0);
	std::cout << to_string(old.get()) << " replaced in " << to_string(value) << "\n";
	std::cout << consume(1, root.get(), state.intnumCreate(6)) << "\n";
	int total = 0;
	Counter::count(value, total);
	std::cout << total << " " << answer() << "\n";

	int first = 0;
	int second = 0;
	counter_of(type_code::float_type, first, second) = 5;
	counter_of(static_cast<type_code>(99), first, second) = 6;
	std::cout << first << second << " " << type_name(type_code::int_type) << " " << type_name(type_code::text_type) << "\n";

	foreign unknown(state);
	std::cout << Evaluator::evaluate(&unknown, variables) << Evaluator::constant(&unknown).has_value() << "\n";
	print_error([&] { to_string(&unknown); });
	print_error([&] { Counter::count(&unknown, total); });
	print_error([&] { type_name(static_cast<type_code>(99)); });
	print_error([&] { ignore(&unknown); });
}
