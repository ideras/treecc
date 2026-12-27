#include "renamed_kind.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	ptr<token> first = state.tokenCreate(Kind::number);
	ptr<token> second = state.literalCreate(Kind::name);
	std::cout << text_length(first.get(), first->kind) << text_length(second.get(), second->kind) << "\n";
	std::cout << (first->getKind() == NodeKind::token) << (second->getKind() == NodeKind::literal) << "\n";
}
