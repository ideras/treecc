#include "member_names.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	state.setLocation("input", 7);
	ptr<literal> number = state.literalCreate("field", 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13);
	std::cout << number->filename << " " << number->linenum << " " << number->getFilename() << " " << number->getLinenum() << "\n";
	number->setFilename("moved");
	number->setLinenum(8);
	std::cout << number->filename << " " << number->linenum << " " << number->getFilename() << " " << number->getLinenum() << "\n";
	std::cout << total(number.get()) << " " << number->literal_kind << number->ptr << number->expression << number->literal_node << number->yy_kind_of << "\n";
	std::cout << number->YYNODESTATE_ << number->name << number->T << "\n";
	std::cout << (number->getKind() == literal_kind) << number->isA(expression_kind) << (number->as<literal>() == number.get()) << "\n";

	ptr<block> body = state.blockCreate("body", 1, 2, 3, 4, 5);
	std::cout << body->filename << " " << body->getFilename() << " " << body->size() << " " << body->getKindName() << "\n";
}
