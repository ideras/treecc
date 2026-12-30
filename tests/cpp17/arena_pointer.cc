#include "arena_pointer.h"
#include <iostream>
#include <optional>
#include <set>
#include <sstream>
#include <type_traits>

static_assert(std::is_nothrow_move_constructible_v<ptr<intnum>>);
static_assert(std::is_nothrow_move_assignable_v<ptr<intnum>>);
static_assert(std::is_trivially_destructible_v<ptr<intnum>>);
static_assert(!std::is_constructible_v<ptr<intnum>, intnum *>);
static_assert(!std::is_constructible_v<ptr<intnum>, ptr<expression>>);
static_assert(!std::is_copy_constructible_v<YYNODESTATE>);
static_assert(!std::is_move_constructible_v<YYNODESTATE>);

template <class Action>
static void print_in_name_order(Action action)
{
	std::ostringstream captured;
	std::streambuf *console = std::cout.rdbuf(captured.rdbuf());
	action();
	std::cout.rdbuf(console);

	std::istringstream lines(captured.str());
	std::multiset<std::string> sorted;
	for(std::string line; std::getline(lines, line);)
	{
		sorted.insert(line);
	}
	for(const std::string &line : sorted)
	{
		std::cout << line << "\n";
	}
}

static void copies_and_moves(YYNODESTATE &state)
{
	ptr<intnum> number = state.intnumCreate(1, make_probe("number"));
	ptr<intnum> copy = number;
	ptr<expression> converted = number;
	std::cout << (copy == number) << (converted == number) << (copy->num) << ((*converted).getKindName()) << "\n";

	ptr<intnum> moved = std::move(copy);
	std::cout << !copy << (moved == number) << "\n";
	ptr<expression> widened = std::move(moved);
	std::cout << !moved << (widened.get() == number.get()) << "\n";

	ptr<expression> target;
	target = std::move(widened);
	std::cout << !widened << (target == number) << "\n";
	ptr<expression> &self = target;
	target = std::move(self);
	std::cout << (target == number) << "\n";
	ptr<intnum> again = number;
	target = std::move(again);
	std::cout << !again << (target == number) << "\n";
	converted = copy;
	std::cout << !converted << "\n";
}

static void empty_pointers(YYNODESTATE &state)
{
	ptr<expression> empty;
	ptr<expression> null = nullptr;
	std::cout << (empty == nullptr) << (nullptr == null) << (empty == null) << (empty != nullptr) << "\n";

	ptr<expression> number = state.intnumCreate(2, make_probe("second"));
	std::cout << (number != nullptr) << (nullptr != number) << (number != empty) << static_cast<bool>(number) << "\n";
	number.reset();
	std::cout << !number << "\n";
	number = state.intnumCreate(3, make_probe("third"));
	number = nullptr;
	std::cout << !number << "\n";
}

static void locations(YYNODESTATE &state)
{
	state.setLocation("source", 7);
	ptr<expression> number = state.intnumCreate(5, make_probe("located"));
	std::cout << number->getFilename() << ":" << number->getLinenum() << "\n";
}

int main()
{
	{
		std::optional<YYNODESTATE> state(std::in_place);
		copies_and_moves(*state);
		empty_pointers(*state);
		locations(*state);
		state->statementCreate(make_probe("statement"));
		std::cout << "releasing\n";
		print_in_name_order([&] { state->releaseNodes(); });
		std::cout << "released\n";
		ptr<expression> reused = state->intnumCreate(4, make_probe("reused"));
		std::cout << reused->getKindName() << "\n";
		std::cout << "destroying the state\n";
		print_in_name_order([&] { state.reset(); });
	}
	std::cout << "destroyed\n";
}
