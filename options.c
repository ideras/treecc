/*
 * options.c - Process options from "treecc" input files.
 *
 * Copyright (C) 2001, 2007  Southern Storm Software, Pty Ltd.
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

#include "system.h"
#include "input.h"
#include "info.h"
#include "options.h"
#include "errors.h"

#ifdef	__cplusplus
extern	"C" {
#endif

/*
 * "track_lines": track line numbers when creating new nodes.
 */
static int TrackLinesOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->track_lines = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "no_singletons": suppress special create code for singletons.
 */
static int NoSingletonsOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->no_singletons = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "reentrant": generate re-entrant tree handling code.
 */
static int ReentrantOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->reentrant = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "force": force source files to be created even if unchanged.
 */
static int ForceOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->force = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "virtual_factory": use virtual factory methods.
 */
static int VirtualFactoryOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->virtual_factory = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "abstract_factory": use abstract factory methods.
 */
static int AbstractFactoryOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->abstract_factory = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "kind_in_vtable": put the kind value in the vtable, and not the node.
 */
static int KindInVtableOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->kind_in_vtable = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "prefix": specify the prefix to use instead of "yy".
 */
static int PrefixOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else
	{
		context->yy_replacement = value;
		return TREECC_OPT_KEEP_VALUE;
	}
}

/*
 * "state_type": specify the type name to use for re-entrant state.
 */
static int StateTypeOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else
	{
		context->state_type = value;
		return TREECC_OPT_KEEP_VALUE;
	}
}

/*
 * "namespace": specify the namespace to use for subsequent definitions.
 */
static int NamespaceOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(*value == '\0')
	{
		/* Put following declarations into the global namespace */
		context->namespace = 0;
		return TREECC_OPT_OK;
	}
	else
	{
		context->namespace = value;
		return TREECC_OPT_KEEP_VALUE;
	}
}

/*
 * "base": specify a new base to use for node type identifiers.
 */
static int BaseOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(*value == '\0')
	{
		return TREECC_OPT_INVALID_VALUE;
	}
	else
	{
		int num = 0;
		while(*value >= '0' && *value <= '9')
		{
			num = num * 10 + (int)(*value - '0');
			++value;
		}
		if(*value != '\0')
		{
			return TREECC_OPT_INVALID_VALUE;
		}
		context->nodeNumber = num;
		return TREECC_OPT_OK;
	}
}

static int IsLateLanguageChange(TreeCCContext *context, int previous)
{
	return context->sawDeclaration && context->language != previous &&
		   (context->language == TREECC_LANG_CPP17 ||
			previous == TREECC_LANG_CPP17);
}

/*
 * "lang": specify the source language to use in the output files.
 */
static int LangOption(TreeCCContext *context, char *value, int flag)
{
	int previous = context->language;
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else
	{
		if(!strcmp(value, "c") || !strcmp(value, "C"))
		{
			context->language = TREECC_LANG_C;
		}
		else if(!strcmp(value, "c++") || !strcmp(value, "C++"))
		{
			context->language = TREECC_LANG_CPP;
		}
		else if(!strcmp(value, "c++17") || !strcmp(value, "C++17"))
		{
			context->language = TREECC_LANG_CPP17;
		}
		else if(!strcmp(value, "java") || !strcmp(value, "Java"))
		{
			context->language = TREECC_LANG_JAVA;
		}
		else if(!strcmp(value, "c#") || !strcmp(value, "C#") ||
		        !strcmp(value, "csharp"))
		{
			context->language = TREECC_LANG_CSHARP;
		}
		else if(!strcmp(value, "ruby") || !strcmp(value, "Ruby"))
		{
			context->language = TREECC_LANG_RUBY;
		}
		else if(!strcmp(value, "php") || !strcmp(value, "PHP"))
		{
			context->language = TREECC_LANG_PHP;
		}
		else if(!strcmp(value, "python") || !strcmp(value, "Python"))
		{
			context->language = TREECC_LANG_PYTHON;
		}
		else
		{
			return TREECC_OPT_INVALID_VALUE;
		}
		if(IsLateLanguageChange(context, previous))
		{
			context->language = previous;
			return TREECC_OPT_TOO_LATE;
		}
		return TREECC_OPT_OK;
	}
}

/*
 * "block_size": specify a new block size for C and C++ allocators.
 */
static int BlockSizeOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(*value == '\0')
	{
		return TREECC_OPT_INVALID_VALUE;
	}
	else
	{
		int num = 0;
		while(*value >= '0' && *value <= '9')
		{
			num = num * 10 + (int)(*value - '0');
			++value;
		}
		if(*value != '\0')
		{
			return TREECC_OPT_INVALID_VALUE;
		}
		context->block_size = num;
		return TREECC_OPT_OK;
	}
}



/*
 * "print_lines": print out line number directives.
 */
static int PrintLineNumberOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->print_lines = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "strip_filenames": strip filenames in #line directives down
 * to their base name, with no directory information.
 */
static int StripFilenamesOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->strip_filenames = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "internal_access": use "internal" access on classes in C#, instead
 * of using "public".  "public_access" is used to select "public".
 */
static int InternalAccessOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->internal_access = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "allocator": use (or don't use) the standard treecc allocator for C/C++.
 */
static int AllocatorOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->use_allocator = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "gc_allocator": use (or don't use) the libgc treecc allocator for C/C++.
 */
static int GCAllocatorOption(TreeCCContext *context, char *value, int flag)
{
	if(value)
	{
		return TREECC_OPT_NO_VALUE;
	}
	else
	{
		context->use_gc_allocator = flag;
		return TREECC_OPT_OK;
	}
}

/*
 * "base_type": use the type as the base type for the root treecc node 
 */
static int BaseTypeOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(*value == '\0')
	{
		context->baseType = 0;
		return TREECC_OPT_OK;
	}
	else
	{
		context->baseType = value;
		return TREECC_OPT_KEEP_VALUE;
	}
}

static int OwnershipOption(TreeCCContext *context, char *value, int flag)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(!strcmp(value, "unique"))
	{
		context->ownership = TREECC_OWNERSHIP_UNIQUE;
		return TREECC_OPT_OK;
	}
	else if(!strcmp(value, "shared"))
	{
		context->ownership = TREECC_OWNERSHIP_SHARED;
		return TREECC_OPT_OK;
	}
	else if(!strcmp(value, "arena"))
	{
		return TREECC_OPT_NOT_IMPLEMENTED;
	}
	else
	{
		return TREECC_OPT_INVALID_VALUE;
	}
}

static int IsIdentifier(const char *str)
{
	if(!TREECC_IS_START_IDENT(*str))
	{
		return 0;
	}
	while(TREECC_IS_IDENT(*str))
	{
		++str;
	}
	return *str == '\0';
}

static int StoreIdentifier(char **name, char *value)
{
	if(!value)
	{
		return TREECC_OPT_NEED_VALUE;
	}
	else if(!IsIdentifier(value))
	{
		return TREECC_OPT_INVALID_VALUE;
	}
	else
	{
		free(*name);
		*name = TreeCCDupString(value);
		return TREECC_OPT_OK;
	}
}

static int PtrNameOption(TreeCCContext *context, char *value, int flag)
{
	return StoreIdentifier(&(context->ptr_name), value);
}

static int KindTypeOption(TreeCCContext *context, char *value, int flag)
{
	return StoreIdentifier(&(context->kind_type), value);
}

#define ALL_LANGUAGES 0
#define NOT_CPP17 1
#define ONLY_CPP17 2

/*
 * Table of option handlers.
 */
typedef struct
{
	const char *name;
	int (*func)(TreeCCContext *context, char *value, int flag);
	int flag;
	int languages;

} TreeCCOptionHandler;
static TreeCCOptionHandler const OptionHandlers[] = {
	{"track_lines",			TrackLinesOption,		1,	ALL_LANGUAGES},
	{"no_track_lines",		TrackLinesOption,		0,	ALL_LANGUAGES},
	{"no_singletons",		NoSingletonsOption,		1,	ALL_LANGUAGES},
	{"singletons",			NoSingletonsOption,		0,	ALL_LANGUAGES},
	{"reentrant",			ReentrantOption,		1,	ALL_LANGUAGES},
	{"no_reentrant",		ReentrantOption,		0,	NOT_CPP17},
	{"force",				ForceOption,			1,	ALL_LANGUAGES},
	{"no_force",			ForceOption,			0,	ALL_LANGUAGES},
	{"virtual_factory",		VirtualFactoryOption,	1,	NOT_CPP17},
	{"no_virtual_factory",	VirtualFactoryOption,	0,	ALL_LANGUAGES},
	{"abstract_factory",	AbstractFactoryOption,	1,	NOT_CPP17},
	{"no_abstract_factory",	AbstractFactoryOption,	0,	ALL_LANGUAGES},
	{"kind_in_vtable",		KindInVtableOption,		1,	ALL_LANGUAGES},
	{"kind_in_node",		KindInVtableOption,		0,	ALL_LANGUAGES},
	{"prefix",				PrefixOption,			0,	ALL_LANGUAGES},
	{"state_type",			StateTypeOption,		0,	ALL_LANGUAGES},
	{"namespace",			NamespaceOption,		0,	ALL_LANGUAGES},
	{"package",				NamespaceOption,		0,	ALL_LANGUAGES},
	{"base",				BaseOption,				0,	ALL_LANGUAGES},
	{"lang",				LangOption,				0,	ALL_LANGUAGES},
	{"block_size",			BlockSizeOption,		0,	NOT_CPP17},
	{"strip_filenames",		StripFilenamesOption,	1,	ALL_LANGUAGES},
	{"print_lines",			PrintLineNumberOption,	1,	ALL_LANGUAGES},
	{"no_print_lines",		PrintLineNumberOption,	0,	ALL_LANGUAGES},
	{"no_strip_filenames",	StripFilenamesOption,	0,	ALL_LANGUAGES},
	{"internal_access",		InternalAccessOption,	1,	ALL_LANGUAGES},
	{"public_access",		InternalAccessOption,	0,	ALL_LANGUAGES},
	{"allocator",			AllocatorOption,		1,	NOT_CPP17},
	{"no_allocator",		AllocatorOption,		0,	NOT_CPP17},
	{"gc_allocator",		GCAllocatorOption,		1,	NOT_CPP17},
	{"no_gc_allocator",		GCAllocatorOption,		0,	ALL_LANGUAGES},
	{"base_type",			BaseTypeOption,			0,	ALL_LANGUAGES},
	{"ownership",			OwnershipOption,		0,	ONLY_CPP17},
	{"ptr_name",			PtrNameOption,			0,	ONLY_CPP17},
	{"kind_type",			KindTypeOption,			0,	ONLY_CPP17},
	{0,						0,						0,	ALL_LANGUAGES},
};

static const TreeCCOptionHandler *FindHandler(const char *name)
{
	const TreeCCOptionHandler *handler;
	for(handler = OptionHandlers; handler->name != 0; ++handler)
	{
		if(!strcmp(name, handler->name))
		{
			return handler;
		}
	}
	return 0;
}

static void ReportOption(TreeCCContext *context, int result, char *name,
						 char *value, char *filename, long linenum)
{
	TreeCCInput *input = context->input;
	switch(result)
	{
		case TREECC_OPT_UNKNOWN:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "unknown option `%s'", name);
		}
		break;

		case TREECC_OPT_INVALID_VALUE:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "invalid value for option `%s'", name);
		}
		break;

		case TREECC_OPT_NEED_VALUE:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "option `%s' requires a value", name);
		}
		break;

		case TREECC_OPT_NO_VALUE:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "option `%s' does not take a value", name);
		}
		break;

		case TREECC_OPT_NOT_IMPLEMENTED:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "`%s' is not implemented yet for option `%s'",
							  value, name);
		}
		break;

		case TREECC_OPT_TOO_LATE:
		{
			TreeCCErrorOnLine(input, filename, linenum,
							  "the language must be selected before "
							  "the first node, enum or operation");
		}
		break;
	}
}

static void RecordUse(TreeCCContext *context,
					  const TreeCCOptionHandler *handler,
					  char *filename, long linenum)
{
	TreeCCOptionUse *use = (TreeCCOptionUse *)malloc(sizeof(TreeCCOptionUse));
	if(!use)
	{
		TreeCCOutOfMemory(context->input);
	}
	use->name = handler->name;
	use->languages = handler->languages;
	use->filename = filename;
	use->linenum = linenum;
	use->next = 0;
	if(context->lastOptionUse)
	{
		context->lastOptionUse->next = use;
	}
	else
	{
		context->firstOptionUse = use;
	}
	context->lastOptionUse = use;
}

int TreeCCOptionAccepted(int result)
{
	return result == TREECC_OPT_OK || result == TREECC_OPT_KEEP_VALUE;
}

int TreeCCOptionProcess(TreeCCContext *context, char *name, char *value,
						char *filename, long linenum)
{
	const TreeCCOptionHandler *handler = FindHandler(name);
	int result = TREECC_OPT_UNKNOWN;
	if(handler)
	{
		result = (*(handler->func))(context, value, handler->flag);
	}
	if(!TreeCCOptionAccepted(result))
	{
		ReportOption(context, result, name, value, filename, linenum);
	}
	else if(handler->languages != ALL_LANGUAGES)
	{
		RecordUse(context, handler, filename, linenum);
	}
	return result;
}

static void ValidateKindType(TreeCCContext *context)
{
	const TreeCCNode *node = TreeCCNodeFind(context, context->kind_type);
	if(node && (node->flags & TREECC_NODE_ENUM_VALUE) == 0)
	{
		TreeCCErrorOnLine(context->input, node->filename, node->linenum,
						  "`%s' is also the name of the generated kind type; "
						  "rename one of them, for example with "
						  "%%option kind_type = \"NodeKind\"",
						  node->name);
	}
}

void TreeCCOptionValidate(TreeCCContext *context)
{
	int isCpp17 = (context->language == TREECC_LANG_CPP17);
	TreeCCOptionUse *use;
	for(use = context->firstOptionUse; use != 0; use = use->next)
	{
		if(isCpp17 && use->languages == NOT_CPP17)
		{
			TreeCCErrorOnLine(context->input, use->filename, use->linenum,
							  "option `%s' is not supported for C++17",
							  use->name);
		}
		else if(!isCpp17 && use->languages == ONLY_CPP17)
		{
			TreeCCErrorOnLine(context->input, use->filename, use->linenum,
							  "option `%s' is only supported for C++17",
							  use->name);
		}
	}
	if(isCpp17)
	{
		ValidateKindType(context);
	}
}

#ifdef	__cplusplus
};
#endif
