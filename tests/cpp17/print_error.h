#ifndef PRINT_ERROR_H
#define PRINT_ERROR_H

#include <iostream>
#include <stdexcept>

template <class Call>
void print_error(Call call)
{
	try
	{
		call();
		std::cout << "no error\n";
	}
	catch(const std::logic_error &error)
	{
		std::cout << error.what() << "\n";
	}
}

#endif
