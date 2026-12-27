/*
 * scan_cpp17.ll - Input file for flex that defines the expression tokens.
 *
 * Copyright (C) 2026  Southern Storm Software, Pty Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

%{
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "expr_cpp17.h"
#include "gram_cpp17.hh"

#define YY_DECL yy::parser::symbol_type yylex(NodeState &state)

static int parse_int(const char *first, const char *last)
{
	int value = 0;
	if(std::from_chars(first, last, value).ec != std::errc())
	{
		throw yy::parser::syntax_error("integer literal out of range");
	}
	return value;
}
%}

%option noyywrap
%option nounput
%option noinput

DIGIT			[0-9]
EXPONENT		[Ee][+-]?{DIGIT}+
WHITE			[ \t\r\f\v]

%%

"int"								{ return yy::parser::make_INT_TYPE(); }
"float"								{ return yy::parser::make_FLOAT_TYPE(); }
[A-Za-z_][A-Za-z0-9_]*				{ return yy::parser::make_IDENTIFIER(yytext); }

{DIGIT}+{EXPONENT}					|
{DIGIT}*"."{DIGIT}+({EXPONENT})?	|
{DIGIT}+"."{DIGIT}*({EXPONENT})?	{ return yy::parser::make_FLOAT(std::strtof(yytext, nullptr)); }
{DIGIT}+							{ return yy::parser::make_INT(parse_int(yytext, yytext + yyleng)); }

"+"									{ return yy::parser::make_PLUS(); }
"-"									{ return yy::parser::make_MINUS(); }
"*"									{ return yy::parser::make_TIMES(); }
"/"									{ return yy::parser::make_DIVIDE(); }
"="									{ return yy::parser::make_ASSIGN(); }
";"									{ return yy::parser::make_SEMICOLON(); }
"("									{ return yy::parser::make_LPAREN(); }
")"									{ return yy::parser::make_RPAREN(); }
"{"									{ return yy::parser::make_LBRACE(); }
"}"									{ return yy::parser::make_RBRACE(); }

{WHITE}+							;

\n									{ state.setLocation(*state.currFilename(), state.currLinenum() + 1); }

.									{ throw yy::parser::syntax_error("invalid character '" + std::string(yytext) + "'"); }

<<EOF>>								{ return yy::parser::make_END(); }

%%

bool parse_program(std::FILE *file, NodeState &state, std::vector<ptr<statement>> &program)
{
	yyrestart(file);
	yy::parser parser(state, program);
	bool parsed = parser.parse() == 0;
	yylex_destroy();
	return parsed;
}
