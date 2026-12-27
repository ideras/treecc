// test virtual and non-virtual operations for C++17

%option lang = "C++17"
%option no_track_lines

%enum color =
{
	red,
	green
}

%node expression %abstract %typedef

%node intnum expression

%operation %virtual int size(expression *e)

size(intnum) { return 1; }

%operation std::optional<int> Painter::paint([expression *e], [color c], ptr<expression> other, int) = {std::nullopt}

paint(expression, red) { return 1; }

paint(intnum, green) { return 2; }

%operation %inline void show(expression *e, int &total)

show(intnum) { ++total; }
