#include "field_types.h"
#include <iostream>

int main()
{
	YYNODESTATE state;
	std::string referenced = "referenced";
	ptr<leaf> outside = state.leafCreate();
	std::vector<ptr<expression>> args;
	args.push_back(state.leafCreate());
	std::unique_ptr<int[]> buffer(new int[1]{6});
	auto add = [](int a, int b) { return a + b; };

	ptr<everything> node = state.everythingCreate(
		"name", "rooted", referenced, std::move(args), {{"nested", {1, 2}}}, add, {1, 2, 3, 4}, {}, {}, {}, std::move(buffer), 3, 1ULL << 40, outside.get(), *outside, color::green, {{"split", 5}}, state.leafCreate(), state.leafCreate());

	referenced = "changed";
	std::cout << node->name << " " << node->rooted << " " << node->reference << "\n";
	std::cout << node->args.size() << " " << node->nested.at("nested").size() << " " << node->function(3, 4) << "\n";
	std::cout << node->fixed[3] << " " << node->computed.size() << " " << node->buffer[0] << " " << node->wide << "\n";
	std::cout << (node->borrowed == outside.get()) << (&node->alias == outside.get()) << (node->shade == color::green) << "\n";
	std::cout << node->split.at("split") << " " << node->constant->getKindName() << " " << node->trailing->getKindName() << "\n";
	std::cout << node->repeated.size() << " " << node->listed.size() << "\n";
	std::cout << node->later.size() << " " << node->unset.empty() << " " << node->zero << " " << (node->nobody == nullptr) << " " << node->length << "\n";
}
