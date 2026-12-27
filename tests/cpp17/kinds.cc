#include "kinds.h"
#include <iostream>
#include <type_traits>

static_assert(std::is_enum_v<type_code> && !std::is_convertible_v<type_code, int>);
static_assert(std::is_enum_v<Kind> && !std::is_convertible_v<Kind, int>);
static_assert(std::is_same_v<decltype(std::declval<expression>().getKind()), Kind>);
static_assert(std::is_same_v<decltype(std::declval<expression>().isA(Kind::plus)), bool>);

static void describe(const char *label, const expression &node)
{
	std::cout << label << ":";
	std::cout << (node.isA(Kind::expression) ? " expression" : "");
	std::cout << (node.isA(Kind::binary) ? " binary" : "");
	std::cout << (node.isA(Kind::plus) ? " plus" : "");
	std::cout << (node.isA(Kind::intnum) ? " intnum" : "") << "\n";
}

int main()
{
	YYNODESTATE state;
	ptr<expression> number = state.intnumCreate(7);
	std::cout << (number->type == type_code::float_type) << "\n";
	number->type = type_code::int_type;
	std::cout << number->as<intnum>()->num << "\n";
	std::cout << (number->as<plus>() == nullptr) << (number->as<binary>() == nullptr) << "\n";
	describe("number", *number);

	ptr<expression> sum = state.plusCreate(std::move(number), state.intnumCreate(8));
	binary *both = sum->as<binary>();
	std::cout << both->right->as<intnum>()->num << "\n";
	const expression &constant = *sum;
	const plus *found = constant.as<plus>();
	std::cout << (found == sum.get()) << (constant.as<intnum>() == nullptr) << "\n";
	const binary *read_only = sum->as<const binary>();
	std::cout << (read_only == both) << (constant.as<const binary>() == both) << (sum->as<const intnum>() == nullptr) << "\n";
	describe("sum", *sum);

	std::cout << state.statementCreate()->getKindName() << "\n";
}
