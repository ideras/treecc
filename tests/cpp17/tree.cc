#include "tree.h"

static ptr<expression> build_tree()
{
	YYNODESTATE state;
	std::vector<ptr<expression>> args;
	args.push_back(state.intnumCreate(1, make_probe("argument")));
	ptr<call> function = state.callCreate("a function with a long name", std::move(args), make_probe("call"));
	std::cout << function->name << " has " << function->args.size() << " arguments\n";
	ptr<intnum> number = state.intnumCreate(3, make_probe("operand"));
	std::cout << "operand " << number->num << "\n";
	return state.plusCreate(std::move(function), std::move(number));
}

int main()
{
	ptr<expression> root = build_tree();
	std::cout << root->getKindName() << " " << (root->getKind() == Kind::plus) << "\n";
	std::cout << "destroying\n";
	root.reset();
	std::cout << "destroyed\n";
}
