// test the owner template, enums, nodes and state type for C++17

%option lang = "C++17"
%option ownership = shared
%option ptr_name = owned
%option namespace = ast
%option no_track_lines

%enum color =
{
	red,
	green
}

%node expression %abstract %typedef

%node painted expression =
{
	color shade;
	const owned<expression> inner;
	%nocreate int uses;
}
