/*
 * cpp17_decl.c - Parse C++17 declarators in "treecc" input files.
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

#include "cpp17_decl.h"
#include "errors.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _tagBracket Bracket;
struct _tagBracket
{
	TreeCCToken open;
	long linenum;
	Bracket *outer;
};

typedef enum
{
	FIELD_DECLARATION,
	PARAMETER_DECLARATION,
	OPERATION_DECLARATION
} DeclarationKind;

typedef struct
{
	TreeCCInput *input;
	DeclarationKind kind;
	char *text;
	int length;
	Bracket *innermost;
	int rejected;
	int skipping;
	int needSpace;
	int isMutable;
} Scanner;

static const char *PunctuatorText(TreeCCToken token)
{
	switch(token)
	{
		case TREECC_TOKEN_LPAREN:
			return "(";
		case TREECC_TOKEN_RPAREN:
			return ")";
		case TREECC_TOKEN_LBRACE:
			return "{";
		case TREECC_TOKEN_RBRACE:
			return "}";
		case TREECC_TOKEN_LSQUARE:
			return "[";
		case TREECC_TOKEN_RSQUARE:
			return "]";
		case TREECC_TOKEN_LANGLE:
			return "<";
		case TREECC_TOKEN_RANGLE:
			return ">";
		case TREECC_TOKEN_COMMA:
			return ",";
		case TREECC_TOKEN_EQUALS:
			return "=";
		case TREECC_TOKEN_STAR:
			return "*";
		case TREECC_TOKEN_REF:
			return "&";
		case TREECC_TOKEN_COLON_COLON:
			return "::";
		default:
			return 0;
	}
}

static int StartsPointerSuffix(Scanner *scanner)
{
	TreeCCToken token = scanner->input->token;
	return !scanner->innermost &&
		   (token == TREECC_TOKEN_STAR || token == TREECC_TOKEN_REF) &&
		   !strchr("*& ", scanner->text[scanner->length - 1]);
}

static void AppendToken(Scanner *scanner)
{
	const char *punctuator = PunctuatorText(scanner->input->token);
	const char *token = punctuator ? punctuator : scanner->input->text;
	int tokenLength = strlen(token);
	char *text;
	if(scanner->skipping)
	{
		return;
	}
	text = (char *)realloc(scanner->text, scanner->length + tokenLength + 2);
	if(!text)
	{
		TreeCCOutOfMemory(scanner->input);
	}
	scanner->text = text;
	if(scanner->length > 0 &&
	   (scanner->input->precededBySpace || scanner->needSpace ||
		StartsPointerSuffix(scanner)))
	{
		text[scanner->length++] = ' ';
	}
	memcpy(text + scanner->length, token, tokenLength + 1);
	scanner->length += tokenLength;
	scanner->needSpace = 0;
}

static void OpenBracket(Scanner *scanner)
{
	Bracket *bracket = (Bracket *)malloc(sizeof(Bracket));
	if(!bracket)
	{
		TreeCCOutOfMemory(scanner->input);
	}
	AppendToken(scanner);
	bracket->open = scanner->input->token;
	bracket->linenum = scanner->input->linenum;
	bracket->outer = scanner->innermost;
	scanner->innermost = bracket;
}

static void DropInnermostBracket(Scanner *scanner)
{
	Bracket *bracket = scanner->innermost;
	scanner->innermost = bracket->outer;
	free(bracket);
}

static int CloseBracket(Scanner *scanner, TreeCCToken open)
{
	Bracket *match = scanner->innermost;
	while(match != 0 && match->open != open &&
		  match->open == TREECC_TOKEN_LANGLE)
	{
		match = match->outer;
	}
	if(!match || match->open != open)
	{
		return 0;
	}
	while(scanner->innermost != match)
	{
		DropInnermostBracket(scanner);
	}
	DropInnermostBracket(scanner);
	AppendToken(scanner);
	if(scanner->skipping && !scanner->innermost)
	{
		scanner->skipping = 0;
		scanner->needSpace = 1;
	}
	return 1;
}

static void SkipDeclarator(Scanner *scanner, const char *message)
{
	if(!scanner->rejected)
	{
		TreeCCError(scanner->input, "%s", message);
	}
	scanner->rejected = 1;
	scanner->skipping = 1;
	OpenBracket(scanner);
}

static int FollowsDecltype(Scanner *scanner)
{
	static const char keyword[] = "decltype";
	int start = scanner->length - (int)(sizeof(keyword) - 1);
	return start >= 0 && !strcmp(scanner->text + start, keyword) &&
		   (start == 0 || !TREECC_IS_IDENT(scanner->text[start - 1]));
}

static int ScanParenthesis(Scanner *scanner)
{
	if(scanner->innermost || FollowsDecltype(scanner))
	{
		OpenBracket(scanner);
		return 1;
	}
	if(scanner->kind == OPERATION_DECLARATION)
	{
		return 0;
	}
	SkipDeclarator(scanner,
				   "function declarators are not supported; "
				   "use `std::function' instead");
	return 1;
}

static void ScanSquareBracket(Scanner *scanner)
{
	if(scanner->innermost)
	{
		OpenBracket(scanner);
	}
	else
	{
		SkipDeclarator(scanner,
					   "C-style arrays are not supported; "
					   "use `std::array' instead");
	}
}

static int ScanSeparator(Scanner *scanner)
{
	if(!scanner->innermost)
	{
		return 0;
	}
	AppendToken(scanner);
	return 1;
}

static void ScanIdentifier(Scanner *scanner)
{
	if(scanner->kind == FIELD_DECLARATION && !scanner->innermost &&
	   !strcmp(scanner->input->text, "mutable"))
	{
		scanner->isMutable = 1;
		scanner->needSpace = 1;
	}
	else
	{
		AppendToken(scanner);
	}
}

static int ScanToken(Scanner *scanner)
{
	switch(scanner->input->token)
	{
		case TREECC_TOKEN_IDENTIFIER:
			ScanIdentifier(scanner);
			return 1;
		case TREECC_TOKEN_COLON_COLON:
		case TREECC_TOKEN_STAR:
		case TREECC_TOKEN_REF:
		case TREECC_TOKEN_CPP_TEXT:
			AppendToken(scanner);
			return 1;
		case TREECC_TOKEN_COMMA:
		case TREECC_TOKEN_EQUALS:
			return ScanSeparator(scanner);
		case TREECC_TOKEN_LANGLE:
		case TREECC_TOKEN_LBRACE:
			OpenBracket(scanner);
			return 1;
		case TREECC_TOKEN_LPAREN:
			return ScanParenthesis(scanner);
		case TREECC_TOKEN_LSQUARE:
			ScanSquareBracket(scanner);
			return 1;
		case TREECC_TOKEN_RANGLE:
			if(!CloseBracket(scanner, TREECC_TOKEN_LANGLE))
			{
				AppendToken(scanner);
			}
			return 1;
		case TREECC_TOKEN_RPAREN:
			return CloseBracket(scanner, TREECC_TOKEN_LPAREN);
		case TREECC_TOKEN_RBRACE:
			return CloseBracket(scanner, TREECC_TOKEN_LBRACE);
		case TREECC_TOKEN_RSQUARE:
			return CloseBracket(scanner, TREECC_TOKEN_LSQUARE);
		default:
			return 0;
	}
}

static void RejectOpenBrackets(Scanner *scanner)
{
	if(!scanner->innermost)
	{
		return;
	}
	TreeCCErrorOnLine(scanner->input, scanner->input->filename,
					  scanner->innermost->linenum, "`%s' is never closed",
					  PunctuatorText(scanner->innermost->open));
	while(scanner->innermost != 0)
	{
		DropInnermostBracket(scanner);
	}
	free(scanner->text);
	scanner->text = 0;
}

static TreeCCCpp17Decl ScanDeclaration(TreeCCInput *input,
									   DeclarationKind kind)
{
	TreeCCCpp17Decl decl = {0, 0, 0, 0};
	Scanner scanner;
	if(input->token != TREECC_TOKEN_IDENTIFIER &&
	   input->token != TREECC_TOKEN_COLON_COLON)
	{
		TreeCCError(input, "type name expected");
		return decl;
	}
	memset(&scanner, 0, sizeof(scanner));
	scanner.input = input;
	scanner.kind = kind;
	input->cppTokens = 1;
	while(ScanToken(&scanner))
	{
		input->parseLiteral = !scanner.innermost;
		TreeCCNextToken(input);
	}
	input->cppTokens = 0;
	input->parseLiteral = 1;
	RejectOpenBrackets(&scanner);
	decl.type = scanner.text;
	decl.isMutable = scanner.isMutable;
	return decl;
}

static int IsWordIn(const char *const *words, const char *word, int length)
{
	for(; *words != 0; ++words)
	{
		if((int)strlen(*words) == length && !strncmp(*words, word, length))
		{
			return 1;
		}
	}
	return 0;
}

static int IsBuiltinTypeWord(const char *word, int length)
{
	static const char *const words[] = {
		"auto", "bool", "char", "char16_t", "char32_t", "const",
		"double", "float", "int", "long", "short", "signed",
		"unsigned", "void", "volatile", "wchar_t", 0};
	return IsWordIn(words, word, length);
}

static int IsQualifier(const char *word, int length)
{
	static const char *const words[] = {
		"class", "const", "enum", "mutable", "struct", "typename", "volatile", 0};
	return IsWordIn(words, word, length);
}

static int CountUnqualifiedWords(const char *type, const char **last,
								 int *lastLength)
{
	int count = 0;
	int length;
	while(*type != '\0')
	{
		length = strcspn(type, " ");
		if(length > 0 && !IsQualifier(type, length))
		{
			*last = type;
			*lastLength = length;
			++count;
		}
		type += length;
		type += strspn(type, " ");
	}
	return count;
}

static int HasOnlyQualifiers(const char *type)
{
	const char *word;
	int length;
	return CountUnqualifiedWords(type, &word, &length) == 0;
}

static int EndsWithScope(const char *text)
{
	int length = strlen(text);
	return length >= 2 && !strcmp(text + length - 2, "::");
}

static char *TrailingIdentifier(char *text)
{
	char *end = text + strlen(text);
	char *start = end;
	while(start > text && TREECC_IS_IDENT(start[-1]))
	{
		--start;
	}
	if(!TREECC_IS_START_IDENT(*start) || IsBuiltinTypeWord(start, end - start))
	{
		return 0;
	}
	return start;
}

static void CutAt(char *text, char *end)
{
	while(end > text && end[-1] == ' ')
	{
		--end;
	}
	*end = '\0';
}

static char *DetachTrailingIdentifier(char *text)
{
	char *start = TrailingIdentifier(text);
	char *identifier;
	if(!start)
	{
		return 0;
	}
	identifier = TreeCCDupString(start);
	CutAt(text, start);
	return identifier;
}

static int HasVariableName(char *text)
{
	char *start = TrailingIdentifier(text);
	char *type;
	int hasName;
	if(!start)
	{
		return 0;
	}
	type = TreeCCDupString(text);
	CutAt(type, type + (start - text));
	hasName = !HasOnlyQualifiers(type) && !EndsWithScope(type);
	free(type);
	return hasName;
}

static char *DetachClassName(TreeCCInput *input, long linenum, char *text)
{
	char *className;
	if(!EndsWithScope(text))
	{
		return 0;
	}
	CutAt(text, text + strlen(text) - 2);
	className = DetachTrailingIdentifier(text);
	if(!className || EndsWithScope(text))
	{
		TreeCCErrorOnLine(input, input->filename, linenum,
						  "operation class name must be a single identifier");
	}
	return className;
}

static TreeCCCpp17Decl ParseVariable(TreeCCInput *input, DeclarationKind kind)
{
	TreeCCCpp17Decl decl = ScanDeclaration(input, kind);
	if(decl.type && HasVariableName(decl.type))
	{
		decl.name = DetachTrailingIdentifier(decl.type);
	}
	return decl;
}

TreeCCCpp17Decl TreeCCCpp17ParseField(TreeCCInput *input)
{
	return ParseVariable(input, FIELD_DECLARATION);
}

TreeCCCpp17Decl TreeCCCpp17ParseParameter(TreeCCInput *input)
{
	return ParseVariable(input, PARAMETER_DECLARATION);
}

TreeCCCpp17Decl TreeCCCpp17ParseOperation(TreeCCInput *input)
{
	long linenum = input->linenum;
	TreeCCCpp17Decl decl = ScanDeclaration(input, OPERATION_DECLARATION);
	if(!decl.type)
	{
		return decl;
	}
	decl.name = DetachTrailingIdentifier(decl.type);
	if(decl.name)
	{
		decl.className = DetachClassName(input, linenum, decl.type);
	}
	if(*decl.type == '\0')
	{
		free(decl.type);
		decl.type = 0;
	}
	return decl;
}

static TreeCCNode *FindNodeByValue(TreeCCContext *context, const char *type)
{
	const char *word;
	int length;
	char *name;
	TreeCCNode *node;
	if(CountUnqualifiedWords(type, &word, &length) != 1)
	{
		return 0;
	}
	name = (char *)malloc(length + 1);
	if(!name)
	{
		TreeCCOutOfMemory(context->input);
	}
	memcpy(name, word, length);
	name[length] = '\0';
	node = TreeCCNodeFind(context, name);
	free(name);
	if(node &&
	   (node->flags & (TREECC_NODE_ENUM | TREECC_NODE_ENUM_VALUE)) != 0)
	{
		return 0;
	}
	return node;
}

void TreeCCCpp17CheckNodeByValue(TreeCCContext *context, const char *type,
								 char *filename, long linenum)
{
	TreeCCNode *node = FindNodeByValue(context, type);
	if(node)
	{
		TreeCCErrorOnLine(context->input, filename, linenum,
						  "node type `%s' cannot be used by value; "
						  "use `%s<%s>' or `%s *'",
						  node->name, context->ptr_name, node->name, node->name);
	}
}

#ifdef __cplusplus
};
#endif
