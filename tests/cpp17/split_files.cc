#include "split_statements.h"
#include <iostream>

int main()
{
	ast::context state;
	ast::owned<ast::expression> root = state.binaryCreate(ast::operator_code::add, state.intnumCreate(1), state.intnumCreate(2));
	std::cout << root->prefix() << root->getKindName() << " " << root->as<ast::binary>()->right->as<ast::intnum>()->num << "\n";
	std::cout << ast::measure::depth(root.get()) << " " << ast::measure::total(root->simplify(state).get()) << "\n";
}
