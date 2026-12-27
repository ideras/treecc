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
#define KIND_TRAIT "yy_kind_of"

static void WriteHeaderStart(TreeCCStream *stream)
{
	TreeCCStreamHeaderTop(stream);
	TreeCCStreamPrint(stream, "\n#include <memory>\n#include <string>\n"
							  "#include <type_traits>\n#include <utility>\n\n");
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
			WriteHeaderStart(stream);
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

static void DefineKind(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context),
						  "inline constexpr int %s_kind = %d;\n",
						  node->name, node->number);
	}
}

static void MapTypeToKind(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		TreeCCStreamPrint(CommonHeader(context),
						  "template<> struct %s<%s> : "
						  "std::integral_constant<int, %s_kind> {};\n",
						  KIND_TRAIT, node->name, node->name);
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

static void WriteFactoryParameter(TreeCCStream *stream,
								  const TreeCCField *field)
{
	TreeCCCpp17WriteMovableDeclaration(stream, field->type, field->name);
}

static void WriteConstructorParameter(TreeCCStream *stream,
									  const TreeCCField *field)
{
	WriteFactoryParameter(stream, field);
	TreeCCStreamPrint(stream, "__");
}

static void WriteFactoryArgument(TreeCCStream *stream,
								 const TreeCCField *field)
{
	TreeCCStreamPrint(stream, "std::forward<");
	TreeCCCpp17WriteMovableType(stream, field->type);
	TreeCCStreamPrint(stream, ">(%s)", field->name);
}

static void WriteConstructorArgument(TreeCCStream *stream,
									 const TreeCCField *field)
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
		TreeCCStreamPrint(stream, "const %s &yy_state", context->state_type);
	}
	WriteCreateFields(stream, node, WriteConstructorParameter,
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

static void DefineCast(TreeCCStream *stream, const char *resultQualifier,
					   const char *methodQualifier)
{
	TreeCCStreamPrint(stream, "\ttemplate<class T> %sT *as()%s\n\t{\n",
					  resultQualifier, methodQualifier);
	TreeCCStreamPrint(stream, "\t\treturn isA(%s<std::remove_cv_t<T>>::value) "
							  "? static_cast<%sT *>(this) : nullptr;\n\t}\n",
					  KIND_TRAIT, resultQualifier);
}

static void DefineCasts(TreeCCStream *stream)
{
	DefineCast(stream, "", "");
	TreeCCStreamPrint(stream, "\n");
	DefineCast(stream, "const ", " const");
}

static void DeclareRootMethods(TreeCCContext *context, TreeCCStream *stream,
							   const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\t%s(const %s &) = delete;\n",
					  node->name, node->name);
	TreeCCStreamPrint(stream, "\t%s &operator=(const %s &) = delete;\n",
					  node->name, node->name);
	TreeCCStreamPrint(stream, "\tvirtual ~%s();\n\n", node->name);
	TreeCCStreamPrint(stream, "\tvirtual int getKind() const;\n");
	TreeCCStreamPrint(stream, "\tvirtual const char *getKindName() const;\n");
	TreeCCStreamPrint(stream, "\tvirtual bool isA(int kind) const;\n\n");
	if(context->track_lines)
	{
		DeclareLocationMethods(stream);
	}
	DefineCasts(stream);
}

static void DeclareDerivedMethods(TreeCCStream *stream, const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "\t~%s() override;\n\n", node->name);
	TreeCCStreamPrint(stream, "\tint getKind() const override;\n");
	TreeCCStreamPrint(stream, "\tconst char *getKindName() const override;\n");
	TreeCCStreamPrint(stream, "\tbool isA(int kind) const override;\n");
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

static void DeclareLocationFields(TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "\nprivate:\n\n");
	TreeCCStreamPrint(stream,
					  "\tstd::shared_ptr<const std::string> filename__;\n");
	TreeCCStreamPrint(stream, "\tlong linenum__;\n");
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
		DeclareDerivedMethods(stream, node);
	}
	else
	{
		DeclareRootMethods(context, stream, node);
	}
	TreeCCCpp17DeclareVirtuals(context, node);
	DeclareConstructor(context, stream, node);
	if(HasLocation(context, node))
	{
		DeclareLocationFields(stream);
	}
	TreeCCStreamPrint(stream, "};\n\n");
}

static void WriteBaseInitializer(TreeCCContext *context, TreeCCStream *stream,
								 const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "%s(", node->parent->name);
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "yy_state");
	}
	WriteCreateFields(stream, node->parent, WriteConstructorArgument,
					  context->track_lines);
	TreeCCStreamPrint(stream, ")");
}

static void WriteFieldInitializer(TreeCCStream *stream,
								  const TreeCCField *field)
{
	TreeCCStreamPrint(stream, "%s(", field->name);
	if(IsCreateField(field))
	{
		WriteConstructorArgument(stream, field);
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
		TreeCCStreamPrint(stream, "%sfilename__(yy_state.currFilename())",
						  separator);
		TreeCCStreamPrint(stream, "%slinenum__(yy_state.currLinenum())",
						  NEXT_INITIALIZER);
	}
	TreeCCStreamPrint(stream, "\n{\n}\n\n");
}

static void ImplementIsA(TreeCCStream *stream, const TreeCCNode *node)
{
	TreeCCStreamPrint(stream, "bool %s::isA(int kind) const\n", node->name);
	TreeCCStreamPrint(stream, "{\n\treturn kind == %s_kind", node->name);
	if(node->parent)
	{
		TreeCCStreamPrint(stream, " || %s::isA(kind)", node->parent->name);
	}
	TreeCCStreamPrint(stream, ";\n}\n\n");
}

static void ImplementLocationMethods(TreeCCStream *stream, const char *name)
{
	TreeCCStreamPrint(stream, "const std::string &%s::getFilename() const\n",
					  name);
	TreeCCStreamPrint(stream, "{\n\tstatic const std::string unknown;\n");
	TreeCCStreamPrint(stream,
					  "\treturn filename__ ? *filename__ : unknown;\n}\n\n");
	TreeCCStreamPrint(stream, "long %s::getLinenum() const\n", name);
	TreeCCStreamPrint(stream, "{\n\treturn linenum__;\n}\n\n");
	TreeCCStreamPrint(stream,
					  "void %s::setFilename(const std::string &filename)\n",
					  name);
	TreeCCStreamPrint(stream, "{\n\tfilename__ = "
							  "std::make_shared<const std::string>(filename);"
							  "\n}\n\n");
	TreeCCStreamPrint(stream, "void %s::setLinenum(long linenum)\n", name);
	TreeCCStreamPrint(stream, "{\n\tlinenum__ = linenum;\n}\n\n");
}

static void ImplementMethods(TreeCCStream *stream, const TreeCCNode *node)
{
	const char *name = node->name;
	TreeCCStreamPrint(stream, "%s::~%s() = default;\n\n", name, name);
	TreeCCStreamPrint(stream, "int %s::getKind() const\n", name);
	TreeCCStreamPrint(stream, "{\n\treturn %s_kind;\n}\n\n", name);
	TreeCCStreamPrint(stream, "const char *%s::getKindName() const\n", name);
	TreeCCStreamPrint(stream, "{\n\treturn \"%s\";\n}\n\n", name);
}

static void ImplementClass(TreeCCContext *context, TreeCCNode *node)
{
	if(IsClass(node))
	{
		ImplementConstructor(context, node->source, node);
		ImplementMethods(node->source, node);
		ImplementIsA(node->source, node);
	}
	if(IsClass(node) && HasLocation(context, node))
	{
		ImplementLocationMethods(node->source, node->name);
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
		WriteCreateFields(stream, node, WriteFactoryParameter, 0);
		TreeCCStreamPrint(stream, ");\n");
	}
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
	WriteCreateFields(stream, node, WriteFactoryParameter, 0);
	TreeCCStreamPrint(stream, ")\n{\n\treturn %s<%s>(new %s(",
					  context->ptr_name, node->name, node->name);
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "*this");
	}
	WriteCreateFields(stream, node, WriteFactoryArgument,
					  context->track_lines);
	TreeCCStreamPrint(stream, "));\n}\n\n");
}

static void DeclareStateType(TreeCCContext *context, TreeCCStream *stream)
{
	TreeCCStreamPrint(stream, "class %s\n{\npublic:\n\n", context->state_type);
	TreeCCStreamPrint(stream, "\tvirtual ~%s() = default;\n\n",
					  context->state_type);
	TreeCCNodeVisitAll(context, DeclareFactory);
	if(context->track_lines)
	{
		TreeCCStreamPrint(stream, "\n");
		TreeCCIncludeSkeleton(context, stream, "cpp17_skel.h");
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
	TreeCCNodeVisitAll(context, ImplementFactory);
}

static void GenerateCommonHeader(TreeCCContext *context)
{
	TreeCCStream *stream = CommonHeader(context);
	DeclareOwnerTemplate(context, stream);
	TreeCCNodeVisitAll(context, DeclareClassName);
	TreeCCStreamPrint(stream, "\n");
	TreeCCNodeVisitAll(context, DefineKind);
	TreeCCStreamPrint(stream, "\ntemplate<class T> struct %s;\n", KIND_TRAIT);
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
