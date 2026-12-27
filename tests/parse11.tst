// test C++ types in fields and operations for C++17

%option lang = "C++17"

%node expression %abstract %typedef
%node intnum expression =
{
	std::string name;
	::std::string rooted;
	const std::string&reference;
	std::vector<ptr<expression>> args;
	std::vector<ptr<expression> > spaced;
	std::function<int(int, int)> function;
	std::array<int, (1 < 2) ? 0x10 : 1'000> computed;
	std::array<char, sizeof("a;,>\"")> quoted;
	std::array<int, 1 << 3> shifted;
	std::unique_ptr<int[]> buffer;
	decltype(1 + 2) deduced;
	unsigned long long wide;
	expression*borrowed;
	expression *const fixed;
	std::map<std::string, /* comment */
			 int>
		split;
	%nocreate std::vector<int> later = {std::vector<int>{1, 2}};
}

%operation std::map<int, int> Evaluator::table(expression *e, std::map<int, int> &env, ::std::string name, const std::string &, unsigned int, ptr<expression> owned)
%operation %virtual std::string to_string(expression *e)

table(intnum) { return env; }
to_string(intnum) { return ""; }
