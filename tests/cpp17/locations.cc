#include "locations.h"
#include <iostream>

static void show(const expression &node)
{
	std::cout << "'" << node.getFilename() << "' " << node.getLinenum() << "\n";
}

static ptr<intnum> locate_in_temporary_state()
{
	tree_state state;
	std::string filename = "a file name that is too long for the small string buffer";
	state.setLocation(filename, 12);
	filename.clear();
	return state.intnumCreate(1);
}

class scanner_state : public tree_state
{
  public:
	std::shared_ptr<const std::string> currFilename() const override
	{
		return std::make_shared<const std::string>("scanner");
	}

	long currLinenum() const override
	{
		return 99;
	}
};

static void show_locations_follow_the_state()
{
	tree_state state;
	ptr<intnum> unlocated = state.intnumCreate(1);
	state.setLocation("first", 1);
	ptr<intnum> first = state.intnumCreate(1);
	state.setLocation("first", 2);
	ptr<intnum> second = state.intnumCreate(1);
	state.setLocation("second", 3);
	ptr<intnum> third = state.intnumCreate(1);
	show(*unlocated);
	show(*first);
	show(*second);
	show(*third);
	third->setFilename("moved");
	third->setLinenum(4);
	show(*third);
}

int main()
{
	show(*locate_in_temporary_state());
	show_locations_follow_the_state();
	scanner_state scanner;
	show(*scanner.intnumCreate(1));
}
