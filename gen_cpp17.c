/*
 * gen_cpp17.c - Generate C++17 source code from "treecc" input files.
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

#include "system.h"
#include "input.h"
#include "info.h"
#include "gen.h"
#include "gen_cpp17.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FIRST_INITIALIZER "\n\t: "
#define NEXT_INITIALIZER ",\n\t  "

static int UsesArena(const TreeCCContext *context)
{
	return context->ownership == TREECC_OWNERSHIP_ARENA;
}

static void WriteHeaderStart(const TreeCCContext *context,
							 TreeCCStream *stream)
{
	TreeCCStreamHeaderTop(stream);
	TreeCCStreamPrint(stream, "\n#include <memory>\n#include <string>\n"
							  "#include <type_traits>\n#include <utility>\n");
	if(UsesArena(context))
	{
		TreeCCStreamPrint(stream, "#include <cstddef>\n"
								  "#include <memory_resource>\n"
								  "#include <new>\n#include <vector>\n");
	}
	TreeCCStreamPrint(stream, "\n");
}

static void WriteSourceStart(TreeCCContext *context, TreeCCStream *stream)
{
	TreeCCStreamSourceTop(stream);
	TreeCCStreamPrint(stream, "\n");
	if(TreeCCCpp17SourceThrows(context, stream))
	{
		TreeCCStreamPrint(stream, "#include <stdexcept>\n\n");
	}
}

static void WriteStreamStarts(TreeCCContext *context)
{
	TreeCCStream *stream;
	for(stream = context->streamList; stream != 0; stream = stream->nextStream)
	{
		if(stream->isHeader)
		{
			WriteHeaderStart(context, stream);
		}
		else
		{
			WriteSourceStart(context, stream);
		}
		if(context->namespace)
		{
			TreeCCStreamPrint(stream, "namespace %s\n{\n\n", context->namespace);
		}
		if(stream->defaultFile)
		{
			stream->dirty = 0;
		}
	}
}

static void WriteStreamEnd(TreeCCContext *context, TreeCCStream *stream)
{
	if(context->namespace)
	{
		TreeCCStreamPrint(stream, "}\n");
	}
	if(stream->isHeader)
	{
		TreeCCStreamHeaderBottom(stream);
	}
	else
	{
		TreeCCStreamSourceBottom(stream);
	}
}

static void WriteStreamEnds(TreeCCContext *context)
{
	TreeCCStream *stream;
	for(stream = context->streamList; stream != 0; stream = stream->nextStream)
	{
		if(stream->defaultFile && !stream->dirty)
		{
			TreeCCStreamClear(stream);
		}
		else
		{
			WriteStreamEnd(context, stream);
		}
	}
}

static void DeclareOwnerTemplate(TreeCCContext *context, TreeCCStream *stream)
{
	const char *smartPointer = "std::unique_ptr";
	if(UsesArena(context))
	{
		TreeCCIncludeSkeleton(context, stream, "cpp17_arena_skel.h");
		return;
	}
	if(context->ownership == TREECC_OWNERSHIP_SHARED)
	{
		smartPointer = "std::shared_ptr";
	}
	TreeCCStreamPrint(stream, "template<class T> using %s = %s<T>;\n\n",
					  context->ptr_name, smartPointer);
}

static int IsClass(const TreeCCNode *node)
{
	return (node->flags & (TREECC_NODE_ENUM | TREECC_NODE_ENUM_VALUE)) == 0;
}

static int HasFactory(const TreeCCNode *node)
{
	return IsClass(node) && (node->flags & TREECC_NODE_ABSTRACT) == 0;
}

static int IsCreateField(const TreeCCField *field)
{
	return (field->flags & TREECC_FIELD_NOCREATE) == 0;
}

static int HasLocation(const TreeCCContext *context, const TreeCCNode *node)
{
	return context->track_lines && !node->parent;
}

static TreeCCStream *CommonHeader(TreeCCContext *context)
{
	return context->commonHeader ? context->commonHeader : context->headerStream;
}

static TreeCCStream *CommonSource(TreeCCContext *context)
{
	return context->commonSource ? context->commonSource : context->sourceStream;
}

static void DeclareClassName(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context), "class %s;\n", node->name);
	}
}

static void DefineKindValue(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context),
						  "\t%s = %d,\n", node->name, node->number);
	}
}

static void DefineKindType(TreeCCContext *context)
{
	TreeCCStream *stream = CommonHeader(context);
	TreeCCStreamPrint(stream, "enum class %s\n{\n", context->kind_type);
	TreeCCNodeVisitAll(context, DefineKindValue);
	TreeCCStreamPrint(stream, "};\n");
}

static void MapTypeToKind(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context),
						  "template<> struct %s__kind_of<%s> : "
						  "std::integral_constant<%s, %s::%s> {};\n",
						  context->yy_replacement, node->name,
						  context->kind_type, context->kind_type, node->name);
	}
}

static void DefineEnum(TreeCCContext *context, TreeCCNode *node)
{
	TreeCCStream *stream = CommonHeader(context);
	const TreeCCNode *value;
	if((node->flags & TREECC_NODE_ENUM) == 0)
	{
		return;
	}
	TreeCCStreamPrint(stream, "enum class %s\n{\n", node->name);
	for(value = node->firstChild; value != 0; value = value->nextSibling)
	{
		TreeCCStreamPrint(stream, "\t%s%s\n", value->name,
						  value->nextSibling ? "," : "");
	}
	TreeCCStreamPrint(stream, "};\n\n");
}

static int IsConstValue(const char *type)
{
	size_t length = strlen(type);
	if(type[length - 1] == '&' || type[length - 1] == '*')
	{
		return 0;
	}
	return (!strncmp(type, "const", 5) && !TREECC_IS_IDENT(type[5])) ||
		   (length > 5 && !strcmp(type + length - 5, "const") &&
			!TREECC_IS_IDENT(type[length - 6]));
}

void TreeCCCpp17WriteMovableType(TreeCCStream *stream, char *type)
{
	if(IsConstValue(type))
	{
		TreeCCStreamPrint(stream, "std::remove_const_t<");
		TreeCCStreamCode(stream, type);
		TreeCCStreamPrint(stream, ">");
	}
	else
	{
		TreeCCStreamCode(stream, type);
	}
}

typedef void (*FieldWriter)(TreeCCStream *stream, const TreeCCField *field);

static void WritePublicParameter(TreeCCStream *stream,
								 const TreeCCField *field)
{
	TreeCCCpp17WriteMovableDeclaration(stream, field->type, field->name);
}

static void WriteParameter(TreeCCStream *stream, const TreeCCField *field)
{
	WritePublicParameter(stream, field);
	TreeCCStreamPrint(stream, "__");
}

static void WriteArgument(TreeCCStream *stream, const TreeCCField *field)
{
	TreeCCStreamPrint(stream, "std::forward<");
	TreeCCCpp17WriteMovableType(stream, field->type);
	TreeCCStreamPrint(stream, ">(%s__)", field->name);
}

static int WriteCreateFields(TreeCCStream *stream, const TreeCCNode *node,
							 FieldWriter writer, int needComma)
{
	const TreeCCField *field;
	if(node->parent)
	{
		needComma = WriteCreateFields(stream, node->parent, writer, needComma);
	}
	for(field = node->fields; field != 0; field = field->next)
	{
		if(IsCreateField(field))
		{
			TreeCCStreamPrint(stream, "%s", needComma ? ", " : "");
			writer(stream, field);
			needComma = 1;
		}
	}
	return needComma;
}

static void WriteConstructorHead(TreeCCContext *context, TreeCCStream *stream,
								 const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "%s(", node->name);
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "const %s &%s__state", context->state_type,
						  context->yy_replacement);
	}
	WriteCreateFields(stream, node, WriteParameter,
					  context->track_lines);
	TreeCCStreamPrint(stream, ")");
}

static void DeclareLocationMethods(TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "\tconst std::string &getFilename() const;\n");
	TreeCCStreamPrint(stream, "\tlong getLinenum() const;\n");
	TreeCCStreamPrint(stream,
					  "\tvoid setFilename(const std::string &filename);\n");
	TreeCCStreamPrint(stream, "\tvoid setLinenum(long linenum);\n\n");
}

static void DefineCast(const TreeCCContext *context, TreeCCStream *stream,
					   const char *resultQualifier,
					   const char *methodQualifier)
{
	TreeCCStreamPrint(stream, "\ttemplate<class T> %sT *as()%s\n\t{\n",
					  resultQualifier, methodQualifier);
	TreeCCStreamPrint(stream,
					  "\t\treturn isA(%s__kind_of<std::remove_cv_t<T>>::value) "
					  "? static_cast<%sT *>(this) : nullptr;\n\t}\n",
					  context->yy_replacement, resultQualifier);
}

static void DefineCasts(const TreeCCContext *context, TreeCCStream *stream)
{
	DefineCast(context, stream, "", "");
	TreeCCStreamPrint(stream, "\n");
	DefineCast(context, stream, "const ", " const");
}

static void DeclareRootMethods(TreeCCContext *context, TreeCCStream *stream,
							   const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\t%s(const %s &) = delete;\n",
					  node->name, node->name);
	TreeCCStreamPrint(stream, "\t%s &operator=(const %s &) = delete;\n",
					  node->name, node->name);
	TreeCCStreamPrint(stream, "\tvirtual ~%s();\n\n", node->name);
	TreeCCStreamPrint(stream, "\tvirtual %s getKind() const;\n",
					  context->kind_type);
	TreeCCStreamPrint(stream, "\tvirtual const char *getKindName() const;\n");
	TreeCCStreamPrint(stream, "\tvirtual bool isA(%s kind) const;\n\n",
					  context->kind_type);
	if(context->track_lines)
	{
		DeclareLocationMethods(stream);
	}
	DefineCasts(context, stream);
}

static void DeclareDerivedMethods(const TreeCCContext *context,
								  TreeCCStream *stream, const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\t~%s() override;\n\n", node->name);
	TreeCCStreamPrint(stream, "\t%s getKind() const override;\n",
					  context->kind_type);
	TreeCCStreamPrint(stream, "\tconst char *getKindName() const override;\n");
	TreeCCStreamPrint(stream, "\tbool isA(%s kind) const override;\n",
					  context->kind_type);
}

static void DeclareFields(TreeCCStream *stream, const TreeCCNode *node)
{
	const TreeCCField *field;
	for(field = node->fields; field != 0; field = field->next)
	{
		TreeCCStreamPrint(
			stream, "\t%s",
			(field->flags & TREECC_FIELD_MUTABLE) != 0 ? "mutable " : "");
		TreeCCCpp17WriteDeclaration(stream, field->type, field->name);
		TreeCCStreamPrint(stream, ";\n");
	}
	if(node->fields)
	{
		TreeCCStreamPrint(stream, "\n");
	}
}

static void DeclareConstructor(TreeCCContext *context, TreeCCStream *stream,
							   const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\nprotected:\n\n");
	TreeCCStreamPrint(stream, "\tfriend class %s;\n\n", context->state_type);
	TreeCCStreamPrint(stream, "\t");
	WriteConstructorHead(context, stream, node);
	TreeCCStreamPrint(stream, ";\n");
}

static void DeclareLocationFields(const TreeCCContext *context,
								  TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "\nprivate:\n\n");
	TreeCCStreamPrint(stream,
					  "\tstd::shared_ptr<const std::string> %s__filename;\n",
					  context->yy_replacement);
	TreeCCStreamPrint(stream, "\tlong %s__linenum;\n",
					  context->yy_replacement);
}

static void DeclareClass(TreeCCContext *context, TreeCCNode *node)
{
	TreeCCStream *stream = node->header;
	const char *base = node->parent ? node->parent->name : context->baseType;
	if(!IsClass(node))
	{
		return;
	}
	TreeCCStreamPrint(stream, "class %s", node->name);
	if(base)
	{
		TreeCCStreamPrint(stream, " : public %s", base);
	}
	TreeCCStreamPrint(stream, "\n{\npublic:\n\n");
	DeclareFields(stream, node);
	if(node->parent)
	{
		DeclareDerivedMethods(context, stream, node);
	}
	else
	{
		DeclareRootMethods(context, stream, node);
	}
	TreeCCCpp17DeclareVirtuals(context, node);
	DeclareConstructor(context, stream, node);
	if(HasLocation(context, node))
	{
		DeclareLocationFields(context, stream);
	}
	TreeCCStreamPrint(stream, "};\n\n");
}

static void WriteBaseInitializer(TreeCCContext *context, TreeCCStream *stream,
								 const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "%s(", node->parent->name);
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "%s__state", context->yy_replacement);
	}
	WriteCreateFields(stream, node->parent, WriteArgument,
					  context->track_lines);
	TreeCCStreamPrint(stream, ")");
}

static void WriteFieldInitializer(TreeCCStream *stream,
								  const TreeCCField *field)
{
	TreeCCStreamPrint(stream, "%s(", field->name);
	if(IsCreateField(field))
	{
		WriteArgument(stream, field);
	}
	else if(field->value)
	{
		TreeCCStreamCode(stream, field->value);
	}
	TreeCCStreamPrint(stream, ")");
}

static const char *WriteFieldInitializers(TreeCCStream *stream,
										  const TreeCCNode *node,
										  const char *separator)
{
	const TreeCCField *field;
	for(field = node->fields; field != 0; field = field->next)
	{
		TreeCCStreamPrint(stream, "%s", separator);
		WriteFieldInitializer(stream, field);
		separator = NEXT_INITIALIZER;
	}
	return separator;
}

static void ImplementConstructor(TreeCCContext *context, TreeCCStream *stream,
								 const TreeCCNode *node)
{
	const char *yy = context->yy_replacement;
	const char *separator = FIRST_INITIALIZER;
	TreeCCStreamPrint(stream, "%s::", node->name);
	WriteConstructorHead(context, stream, node);
	if(node->parent)
	{
		TreeCCStreamPrint(stream, "%s", separator);
		WriteBaseInitializer(context, stream, node);
		separator = NEXT_INITIALIZER;
	}
	separator = WriteFieldInitializers(stream, node, separator);
	if(HasLocation(context, node))
	{
		TreeCCStreamPrint(stream, "%s%s__filename(%s__state.currFilename())",
						  separator, yy, yy);
		TreeCCStreamPrint(stream, "%s%s__linenum(%s__state.currLinenum())",
						  NEXT_INITIALIZER, yy, yy);
	}
	TreeCCStreamPrint(stream, "\n{\n}\n\n");
}

static void ImplementIsA(const TreeCCContext *context, TreeCCStream *stream,
						 const TreeCCNode *node)
{
	const char *kind = context->kind_type;
	TreeCCStreamPrint(stream, "bool %s::isA(%s kind__) const\n", node->name,
					  kind);
	TreeCCStreamPrint(stream, "{\n\treturn kind__ == %s::%s", kind,
					  node->name);
	if(node->parent)
	{
		TreeCCStreamPrint(stream, " || %s::isA(kind__)", node->parent->name);
	}
	TreeCCStreamPrint(stream, ";\n}\n\n");
}

static void ImplementLocationMethods(const TreeCCContext *context,
									 TreeCCStream *stream, const char *name)
{
	const char *yy = context->yy_replacement;
	TreeCCStreamPrint(stream, "const std::string &%s::getFilename() const\n",
					  name);
	TreeCCStreamPrint(stream, "{\n\tstatic const std::string unknown__;\n");
	TreeCCStreamPrint(
		stream, "\treturn %s__filename ? *%s__filename : unknown__;\n}\n\n",
		yy, yy);
	TreeCCStreamPrint(stream, "long %s::getLinenum() const\n", name);
	TreeCCStreamPrint(stream, "{\n\treturn %s__linenum;\n}\n\n", yy);
	TreeCCStreamPrint(stream,
					  "void %s::setFilename(const std::string &filename__)\n",
					  name);
	TreeCCStreamPrint(stream,
					  "{\n\t%s__filename = "
					  "std::make_shared<const std::string>(filename__);"
					  "\n}\n\n",
					  yy);
	TreeCCStreamPrint(stream, "void %s::setLinenum(long linenum__)\n", name);
	TreeCCStreamPrint(stream, "{\n\t%s__linenum = linenum__;\n}\n\n", yy);
}

static void ImplementMethods(const TreeCCContext *context, TreeCCStream *stream,
							 const TreeCCNode *node)
{
	const char *kind = context->kind_type;
	const char *name = node->name;
	TreeCCStreamPrint(stream, "%s::~%s() = default;\n\n", name, name);
	TreeCCStreamPrint(stream, "%s %s::getKind() const\n", kind, name);
	TreeCCStreamPrint(stream, "{\n\treturn %s::%s;\n}\n\n", kind, name);
	TreeCCStreamPrint(stream, "const char *%s::getKindName() const\n", name);
	TreeCCStreamPrint(stream, "{\n\treturn \"%s\";\n}\n\n", name);
}

static void ImplementClass(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		ImplementConstructor(context, node->source, node);
		ImplementMethods(context, node->source, node);
		ImplementIsA(context, node->source, node);
	}
	if(IsClass(node) && HasLocation(context, node))
	{
		ImplementLocationMethods(context, node->source, node->name);
	}
	TreeCCCpp17ImplementVirtuals(context, node);
}

static void DeclareFactory(TreeCCContext *context, TreeCCNode *node)
{
	TreeCCStream *stream = CommonHeader(context);
	if(HasFactory(node))
	{
		TreeCCStreamPrint(stream, "\t%s<%s> %sCreate(",
						  context->ptr_name, node->name, node->name);
		WriteCreateFields(stream, node, WritePublicParameter, 0);
		TreeCCStreamPrint(stream, ");\n");
	}
}

static int IsRootClass(const TreeCCNode *node)
{
	return IsClass(node) && !node->parent;
}

static const TreeCCNode *RootOf(const TreeCCNode *node)
{
	while(node->parent)
	{
		node = node->parent;
	}
	return node;
}

static void WriteConstructorArguments(TreeCCContext *context,
									  TreeCCStream *stream,
									  const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "(");
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "*this");
	}
	WriteCreateFields(stream, node, WriteArgument,
					  context->track_lines);
	TreeCCStreamPrint(stream, ")");
}

static void ImplementHeapCreation(TreeCCContext *context, TreeCCStream *stream,
								  const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\treturn %s<%s>(new %s",
					  context->ptr_name, node->name, node->name);
	WriteConstructorArguments(context, stream, node);
	TreeCCStreamPrint(stream, ");\n");
}

static void ImplementArenaCreation(TreeCCContext *context,
								   TreeCCStream *stream, const TreeCCNode *node)
{
	const char *yy = context->yy_replacement;
	const char *name = node->name;
	TreeCCStreamPrint(stream,
					  "\tstd::unique_ptr<%s, %s__destroy_node> %s__node(\n"
					  "\t\t::new(%s__resource.allocate(sizeof(%s), alignof(%s))) "
					  "%s",
					  name, yy, yy, yy, name, name, name);
	WriteConstructorArguments(context, stream, node);
	TreeCCStreamPrint(stream,
					  ");\n\t%s *%s__result = %s__node.get();\n"
					  "\t%s__%s__nodes.push_back(std::move(%s__node));\n"
					  "\treturn %s<%s>(%s__result);\n",
					  name, yy, yy, yy, RootOf(node)->name, yy,
					  context->ptr_name, name, yy);
}

static void ImplementFactory(TreeCCContext *context, TreeCCNode *node)
{
	TreeCCStream *stream = CommonSource(context);
	if(!HasFactory(node))
	{
		return;
	}
	TreeCCStreamPrint(stream, "%s<%s> %s::%sCreate(", context->ptr_name,
					  node->name, context->state_type, node->name);
	WriteCreateFields(stream, node, WriteParameter, 0);
	TreeCCStreamPrint(stream, ")\n{\n");
	if(UsesArena(context))
	{
		ImplementArenaCreation(context, stream, node);
	}
	else
	{
		ImplementHeapCreation(context, stream, node);
	}
	TreeCCStreamPrint(stream, "}\n\n");
}

static void DeclareNodeList(TreeCCContext *context, TreeCCNode *node)
{
	const char *yy = context->yy_replacement;
	if(IsRootClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context),
						  "\tstd::vector<std::unique_ptr<%s, %s__destroy_node>> "
						  "%s__%s__nodes;\n",
						  node->name, yy, yy, node->name);
	}
}

static void DeclareArenaStorage(TreeCCContext *context, TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "\nprivate:\n\n"
							  "\tstd::pmr::monotonic_buffer_resource "
							  "%s__resource;\n",
					  context->yy_replacement);
	TreeCCNodeVisitAll(context, DeclareNodeList);
}

static void ClearNodeList(TreeCCContext *context, TreeCCNode *node)
{
	if(IsRootClass(node))
	{
		TreeCCStreamPrint(CommonSource(context), "\t%s__%s__nodes.clear();\n",
						  context->yy_replacement, node->name);
	}
}

static void ImplementArenaMethods(TreeCCContext *context)
{
	TreeCCStream *stream = CommonSource(context);
	const char *state = context->state_type;
	TreeCCStreamPrint(stream, "%s::%s() = default;\n\n", state, state);
	TreeCCStreamPrint(stream, "%s::~%s() = default;\n\n", state, state);
	TreeCCStreamPrint(stream, "void %s::releaseNodes() noexcept\n{\n", state);
	TreeCCNodeVisitAll(context, ClearNodeList);
	TreeCCStreamPrint(stream, "\t%s__resource.release();\n}\n\n",
					  context->yy_replacement);
}

static void DeclareStateLifetime(TreeCCContext *context, TreeCCStream *stream)
{
	const char *state = context->state_type;
	if(UsesArena(context))
	{
		TreeCCStreamPrint(stream, "\t%s();\n\tvirtual ~%s();\n\n",
						  state, state);
	}
	else
	{
		TreeCCStreamPrint(stream, "\tvirtual ~%s() = default;\n\n", state);
	}
}

static void DeclareStateType(TreeCCContext *context, TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "class %s\n{\npublic:\n\n", context->state_type);
	DeclareStateLifetime(context, stream);
	TreeCCNodeVisitAll(context, DeclareFactory);
	if(UsesArena(context))
	{
		TreeCCStreamPrint(stream, "\tvoid releaseNodes() noexcept;\n");
	}
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "\n");
		TreeCCIncludeSkeleton(context, stream, "cpp17_skel.h");
	}
	if(UsesArena(context))
	{
		DeclareArenaStorage(context, stream);
	}
	TreeCCStreamPrint(stream, "};\n\n");
}

static void ImplementStateType(TreeCCContext *context)
{
	if(context->track_lines)
	{
		TreeCCIncludeSkeleton(context, CommonSource(context), "cpp17_skel.cc");
		TreeCCStreamPrint(CommonSource(context), "\n");
	}
	if(UsesArena(context))
	{
		ImplementArenaMethods(context);
	}
	TreeCCNodeVisitAll(context, ImplementFactory);
}

static void GenerateCommonHeader(TreeCCContext *context)
{
	TreeCCStream *stream = CommonHeader(context);
	DeclareOwnerTemplate(context, stream);
	TreeCCNodeVisitAll(context, DeclareClassName);
	TreeCCStreamPrint(stream, "\n");
	DefineKindType(context);
	TreeCCStreamPrint(stream, "\ntemplate<class T> struct %s__kind_of;\n",
					  context->yy_replacement);
	TreeCCNodeVisitAll(context, MapTypeToKind);
	TreeCCStreamPrint(stream, "\n");
	TreeCCNodeVisitAll(context, DefineEnum);
	DeclareStateType(context, stream);
}

void TreeCCGenerateCpp17(TreeCCContext *context)
{
	TreeCCCpp17NameParameters(context);
	WriteStreamStarts(context);
	GenerateCommonHeader(context);
	TreeCCNodeVisitAll(context, DeclareClass);
	TreeCCCpp17DeclareNonVirtuals(context);
	ImplementStateType(context);
	TreeCCNodeVisitAll(context, ImplementClass);
	TreeCCCpp17ImplementNonVirtuals(context);
	WriteStreamEnds(context);
}

#ifdef __cplusplus
};
#endif
