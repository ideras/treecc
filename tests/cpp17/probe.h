#ifndef PROBE_H
#define PROBE_H

#include <iostream>
#include <memory>
#include <string>

struct announce_release
{
	void operator()(std::string *name) const
	{
		std::cout << "released " << *name << "\n";
		delete name;
	}
};

using probe = std::unique_ptr<std::string, announce_release>;

inline probe make_probe(const std::string &name)
{
	return probe(new std::string(name));
}

#endif
