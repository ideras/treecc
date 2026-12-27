#include "trigger_combinations.h"
#include "print_error.h"

int main()
{
	YYNODESTATE state;
	ptr<int_type> number = state.int_typeCreate(16);
	ptr<float_type> real = state.float_typeCreate();
	type_node *i = number.get();
	type_node *f = real.get();
	std::cout << coerce(i, i, state.float_typeCreate()) << " " << coerce(i, f, nullptr) << " "
			  << coerce(f, i, nullptr) << " " << coerce(f, f, nullptr) << "\n";

	int calls = 0;
	std::cout << coerce_split(i, calls, i, nullptr);
	std::cout << " " << coerce_split(i, calls, f, state.int_typeCreate(0));
	std::cout << " " << coerce_split(f, calls, i, state.float_typeCreate()) << " " << calls << "\n";

	std::cout << result_type(operator_code::add, i, state.float_typeCreate(), calls)->getKindName();
	std::cout << " " << (result_type(operator_code::divide, i, state.float_typeCreate(), calls) == nullptr);
	std::cout << " " << result_type(operator_code::divide, f, state.float_typeCreate(), calls)->getKindName() << " " << calls << " " << bits(i) << "\n";

	std::string trace;
	Trace::visit(i, operator_code::add, trace, state.float_typeCreate());
	Trace::visit(f, operator_code::add, trace, nullptr);
	std::cout << trace << "\n";
	std::cout << rank(operator_code::add, operator_code::add, f) << rank(operator_code::add, operator_code::divide, i) << rank(operator_code::divide, operator_code::add, i) << "\n";

	std::cout << pair(i, f) << ", " << pair(f, f) << ", " << pair(f, i) << " " << same(i, i) << same(f, f) << same(i, f) << "\n";

	clear(i, 0);
	clear(f, 0);
	std::cout << bits(i) << " " << bits(f) << " " << version() << "\n";

	operator_code unknown = static_cast<operator_code>(99);
	std::cout << rank(unknown, operator_code::add, i) << rank(operator_code::add, unknown, i) << "\n";
	print_error([&] { result_type(unknown, i, nullptr, calls); });
	print_error([&] { Trace::visit(i, unknown, trace, nullptr); });
}
