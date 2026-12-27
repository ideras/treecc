/*
 * gram_cpp17.yy - Expression example grammar file for C++17.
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

%require "3.2"
%skeleton "lalr1.cc"
%define api.token.constructor
%define api.value.type variant
%define api.value.automove
%define parse.error verbose

%param { NodeState &state }
%parse-param { std::vector<ptr<statement>> &program }

%code requires {
#include "expr_cpp17.h"
}

%code {
#include <iostream>

yy::parser::symbol_type yylex(NodeState &state);
}

%token END 0 "end of input"
%token INT_TYPE "int" FLOAT_TYPE "float"
%token PLUS "+" MINUS "-" TIMES "*" DIVIDE "/" ASSIGN "=" SEMICOLON ";"
%token LPAREN "(" RPAREN ")" LBRACE "{" RBRACE "}"
%token <int> INT "integer"
%token <float> FLOAT "floating-point number"
%token <std::string> IDENTIFIER "identifier"

%type <ptr<expression>> pexpr uexpr mexpr expr
%type <ptr<statement>> stmt
%type <std::vector<ptr<statement>>> stmts

%start file
%%

file: stmts                         { program = $1; }
    ;

stmts: %empty                       { }
     | stmts stmt                   { $$ = $1; $$.push_back($2); }
     ;

stmt: expr ";"                      { $$ = state.printCreate($1); }
    | IDENTIFIER "=" expr ";"       { $$ = state.assignCreate($1, $3); }
    | "{" stmts "}"                 { $$ = state.blockCreate($2); }
    ;

expr: mexpr                         { $$ = $1; }
    | expr "+" mexpr                { $$ = state.plusCreate($1, $3); }
    | expr "-" mexpr                { $$ = state.minusCreate($1, $3); }
    ;

mexpr: uexpr                        { $$ = $1; }
     | mexpr "*" uexpr              { $$ = state.multiplyCreate($1, $3); }
     | mexpr "/" uexpr              { $$ = state.divideCreate($1, $3); }
     ;

uexpr: pexpr                        { $$ = $1; }
     | "-" uexpr                    { $$ = state.negateCreate($2); }
     | "(" "int" ")" uexpr          { $$ = state.castCreate($4, type_code::int_type); }
     | "(" "float" ")" uexpr        { $$ = state.castCreate($4, type_code::float_type); }
     ;

pexpr: INT                          { $$ = state.intnumCreate($1); }
     | FLOAT                        { $$ = state.floatnumCreate($1); }
     | IDENTIFIER                   { $$ = state.variableCreate($1); }
     | "(" expr ")"                 { $$ = $2; }
     ;

%%

void yy::parser::error(const std::string &message)
{
	std::cerr << *state.currFilename() << ":" << state.currLinenum() << ": " << message << std::endl;
}
