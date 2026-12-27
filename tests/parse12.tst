// test type errors for C++17

%option block_size = "10"
%option lang = "C++17"

%node expression %abstract %typedef
%node holder expression =
{
	expression child;
	int a[4];
	std::string name;
	std::vector<int broken;
}
