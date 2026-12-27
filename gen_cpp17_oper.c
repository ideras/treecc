/*
 * gen_cpp17_oper.c - Generate C++17 code for "treecc" operations.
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

#define MAYBE_UNUSED "[[maybe_unused]] "

static void WriteDeclaredName(TreeCCStream *stream, const char *type,
							  const char *name)
{
	char last = type[strlen(type) - 1];
	TreeCCStreamPrint(stream, "%s%s", last == '*' || last == '&' ? "" : " ",
					  name);
}

void TreeCCCpp17WriteDeclaration(TreeCCStream *stream, char *type,
								 const char *name)
{
	TreeCCStreamCode(stream, type);
	WriteDeclaredName(stream, type, name);
}

void TreeCCCpp17WriteMovableDeclaration(TreeCCStream *stream, char *type,
										const char *name)
{
	TreeCCCpp17WriteMovableType(stream, type);
	WriteDeclaredName(stream, type, name);
}

static void WriteQualifiedName(TreeCCStream *stream, const char *className,
							   const char *name)
{
	if(className)
	{
		TreeCCStreamPrint(stream, "%s::", className);
	}
	TreeCCStreamPrint(stream, "%s", name);
}

static void WriteQualifiedDeclaration(TreeCCStream *stream, char *type,
									  const char *className, const char *name)
{
	TreeCCCpp17WriteDeclaration(stream, type, "");
	WriteQualifiedName(stream, className, name);
}

static void WriteParameter(TreeCCStream *stream, const char *attribute,
						   const TreeCCParam *param)
{
	TreeCCStreamPrint(stream, "%s", attribute);
	if(param->name)
	{
		TreeCCCpp17WriteDeclaration(stream, param->type, param->name);
	}
	else
	{
		TreeCCStreamCode(stream, param->type);
	}
}

static void WriteSignature(TreeCCStream *stream, const char *className,
						   const TreeCCVirtual *virt, const char *attribute)
{
	const TreeCCParam *param;
	WriteQualifiedDeclaration(stream, virt->returnType, className, virt->name);
	TreeCCStreamPrint(stream, "(");
	for(param = virt->params; param != 0; param = param->next)
	{
		WriteParameter(stream, attribute, param);
		TreeCCStreamPrint(stream, "%s", param->next ? ", " : "");
	}
	TreeCCStreamPrint(stream, ")");
}

static void DeclareIntroducedVirtuals(TreeCCContext *context,
									  TreeCCNode *node)
{
	const TreeCCVirtual *virt;
	for(virt = node->virtuals; virt != 0; virt = virt->next)
	{
		int isPure = !TreeCCOperationFindCase(context, node, virt->name);
		TreeCCStreamPrint(node->header, "\n\tvirtual ");
		WriteSignature(node->header, 0, virt, "");
		TreeCCStreamPrint(node->header, "%s;\n", isPure ? " = 0" : "");
	}
}

static void DeclareOverridingVirtuals(TreeCCContext *context, TreeCCNode *node,
									  const TreeCCNode *ancestor)
{
	const TreeCCVirtual *virt;
	if(!ancestor)
	{
		return;
	}
	DeclareOverridingVirtuals(context, node, ancestor->parent);
	for(virt = ancestor->virtuals; virt != 0; virt = virt->next)
	{
		if(TreeCCOperationFindCase(context, node, virt->name))
		{
			TreeCCStreamPrint(node->header, "\n\t");
			WriteSignature(node->header, 0, virt, "");
			TreeCCStreamPrint(node->header, " override;\n");
		}
	}
}

void TreeCCCpp17DeclareVirtuals(TreeCCContext *context, TreeCCNode *node)
{
	DeclareOverridingVirtuals(context, node, node->parent);
	DeclareIntroducedVirtuals(context, node);
}

static void WriteCaseCode(TreeCCStream *stream,
						  const TreeCCOperationCase *operCase)
{
	TreeCCStreamLine(stream, operCase->codeLinenum, operCase->codeFilename);
	TreeCCStreamPrint(stream, "{");
	TreeCCStreamCode(stream, operCase->code);
	TreeCCStreamPrint(stream, "}\n");
	TreeCCStreamFixLine(stream);
}

static void ImplementVirtual(const TreeCCNode *node, const TreeCCVirtual *virt,
							 const TreeCCOperationCase *operCase)
{
	TreeCCStream *stream = node->source;
	const char *receiver = virt->oper->params->name;
	WriteSignature(stream, node->name, virt, MAYBE_UNUSED);
	TreeCCStreamPrint(stream, "\n");
	if(!receiver || !strcmp(receiver, "this"))
	{
		WriteCaseCode(stream, operCase);
	}
	else
	{
		TreeCCStreamPrint(stream, "{\n\t" MAYBE_UNUSED "%s *%s = this;\n",
						  node->name, receiver);
		WriteCaseCode(stream, operCase);
		TreeCCStreamPrint(stream, "}\n");
	}
	TreeCCStreamPrint(stream, "\n");
}

static void ImplementVirtualsOf(TreeCCContext *context, TreeCCNode *node,
								const TreeCCNode *ancestor)
{
	const TreeCCVirtual *virt;
	if(!ancestor)
	{
		return;
	}
	ImplementVirtualsOf(context, node, ancestor->parent);
	for(virt = ancestor->virtuals; virt != 0; virt = virt->next)
	{
		const TreeCCOperationCase *operCase =
			TreeCCOperationFindCase(context, node, virt->name);
		if(operCase)
		{
			ImplementVirtual(node, virt, operCase);
		}
	}
}

void TreeCCCpp17ImplementVirtuals(TreeCCContext *context, TreeCCNode *node)
{
	ImplementVirtualsOf(context, node, node);
}

static int IsNonVirtual(const TreeCCOperation *oper)
{
	return (oper->flags & TREECC_OPER_VIRTUAL) == 0;
}

static int IsInline(const TreeCCOperation *oper)
{
	return (oper->flags & TREECC_OPER_INLINE) != 0;
}

static int IsNodeTrigger(TreeCCContext *context, const TreeCCParam *param)
{
	return (param->flags & TREECC_PARAM_TRIGGER) != 0 &&
		   (TreeCCNodeFindByType(context, param->type)->flags &
			TREECC_NODE_ENUM) == 0;
}

static void NameParameters(TreeCCContext *context, TreeCCOperation *oper)
{
	TreeCCParam *param;
	int number = 1;
	if(!IsNonVirtual(oper))
	{
		return;
	}
	for(param = oper->params; param != 0; param = param->next)
	{
		if(!param->name)
		{
			char name[64];
			sprintf(name, "P%d__", number);
			param->name = TreeCCDupString(name);
			++number;
		}
	}
}

void TreeCCCpp17NameParameters(TreeCCContext *context)
{
	TreeCCOperationVisitAll(context, NameParameters);
}

static void DeclareOperation(TreeCCStream *stream, const TreeCCOperation *oper)
{
	const TreeCCParam *param;
	TreeCCCpp17WriteDeclaration(stream, oper->returnType, oper->name);
	TreeCCStreamPrint(stream, "(");
	for(param = oper->params; param != 0; param = param->next)
	{
		WriteParameter(stream, "", param);
		TreeCCStreamPrint(stream, "%s", param->next ? ", " : "");
	}
	TreeCCStreamPrint(stream, ");\n");
}

static int IsMemberOf(const TreeCCOperation *oper, const char *className)
{
	return IsNonVirtual(oper) && oper->className &&
		   !strcmp(oper->className, className);
}

static int IsFirstMember(const TreeCCContext *context,
						 const TreeCCOperation *oper)
{
	const TreeCCOperation *first = context->firstOperation;
	while(!IsMemberOf(first, oper->className))
	{
		first = first->nextDeclared;
	}
	return first == oper;
}

static void DeclareOperationClass(const TreeCCOperation *first)
{
	TreeCCStream *stream = first->header;
	const TreeCCOperation *oper;
	TreeCCStreamPrint(stream, "class %s\n{\npublic:\n\n", first->className);
	for(oper = first; oper != 0; oper = oper->nextDeclared)
	{
		if(IsMemberOf(oper, first->className))
		{
			TreeCCStreamPrint(stream, "\tstatic ");
			DeclareOperation(stream, oper);
		}
	}
	TreeCCStreamPrint(stream, "};\n\n");
}

void TreeCCCpp17DeclareNonVirtuals(TreeCCContext *context)
{
	const TreeCCOperation *oper;
	for(oper = context->firstOperation; oper != 0; oper = oper->nextDeclared)
	{
		if(IsNonVirtual(oper) && !oper->className)
		{
			DeclareOperation(oper->header, oper);
			TreeCCStreamPrint(oper->header, "\n");
		}
		else if(IsNonVirtual(oper) && IsFirstMember(context, oper))
		{
			DeclareOperationClass(oper);
		}
	}
}

static int ThrowsWithoutCase(const TreeCCOperation *oper)
{
	return IsNonVirtual(oper) && oper->numTriggers > 0 && !oper->defValue;
}

int TreeCCCpp17SourceThrows(const TreeCCContext *context,
							const TreeCCStream *source)
{
	const TreeCCOperation *oper;
	for(oper = context->firstOperation; oper != 0; oper = oper->nextDeclared)
	{
		if(oper->source == source && ThrowsWithoutCase(oper))
		{
			return 1;
		}
	}
	return 0;
}

static void Indent(TreeCCStream *stream, int indent)
{
	while(indent-- > 0)
	{
		TreeCCStreamPrint(stream, "\t");
	}
}

static void GenBoundary(TreeCCContext *context, TreeCCStream *stream,
						TreeCCOperation *oper)
{
}

static void WriteDispatchParameter(TreeCCContext *context, TreeCCStream *stream,
								   const TreeCCOperation *oper,
								   const TreeCCParam *param)
{
	if(IsNodeTrigger(context, param))
	{
		WriteParameter(stream, "", param);
		TreeCCStreamPrint(stream, "__");
	}
	else
	{
		TreeCCStreamPrint(stream, "%s", IsInline(oper) ? MAYBE_UNUSED : "");
		TreeCCCpp17WriteMovableDeclaration(stream, param->type, param->name);
	}
}

static void WriteDispatchParameters(TreeCCContext *context,
									TreeCCStream *stream,
									const TreeCCOperation *oper)
{
	const TreeCCParam *param;
	TreeCCStreamPrint(stream, "(");
	for(param = oper->params; param != 0; param = param->next)
	{
		WriteDispatchParameter(context, stream, oper, param);
		TreeCCStreamPrint(stream, "%s", param->next ? ", " : "");
	}
	TreeCCStreamPrint(stream, ")\n{\n");
}

static void GenEntry(TreeCCContext *context, TreeCCStream *stream,
					 TreeCCOperation *oper)
{
	WriteQualifiedDeclaration(stream, oper->returnType, oper->className,
							  oper->name);
	WriteDispatchParameters(context, stream, oper);
}

static void GenSplitEntry(TreeCCContext *context, TreeCCStream *stream,
						  TreeCCOperation *oper, int number)
{
	TreeCCStreamPrint(stream, "static ");
	TreeCCCpp17WriteDeclaration(stream, oper->returnType, oper->name);
	TreeCCStreamPrint(stream, "_split_%d__", number);
	WriteDispatchParameters(context, stream, oper);
}

static void GenSwitchHead(TreeCCContext *context, TreeCCStream *stream,
						  char *paramName, int level, int isEnum)
{
	Indent(stream, level * 2 + 1);
	TreeCCStreamPrint(stream, "switch(%s%s)\n", paramName,
					  isEnum ? "" : "__->getKind()");
	Indent(stream, level * 2 + 1);
	TreeCCStreamPrint(stream, "{\n");
}

static void GenSelector(TreeCCContext *context, TreeCCStream *stream,
						TreeCCNode *node, int level)
{
	if((node->flags & TREECC_NODE_ENUM) != 0)
	{
		return;
	}
	Indent(stream, level * 2 + 2);
	if((node->flags & TREECC_NODE_ENUM_VALUE) != 0)
	{
		TreeCCStreamPrint(stream, "case %s::%s:\n", node->parent->name,
						  node->name);
	}
	else
	{
		TreeCCStreamPrint(stream, "case %s::%s:\n", context->kind_type,
						  node->name);
	}
}

static void GenEndSelectors(TreeCCContext *context, TreeCCStream *stream,
							int level)
{
	Indent(stream, level * 2 + 2);
	TreeCCStreamPrint(stream, "{\n");
}

typedef struct
{
	const TreeCCParam *param;
	const TreeCCTrigger *trigger;
} CaseParam;

static CaseParam FirstCaseParam(const TreeCCOperationCase *operCase)
{
	CaseParam first;
	first.param = operCase->oper->params;
	first.trigger = operCase->triggers;
	return first;
}

static CaseParam NextCaseParam(CaseParam current)
{
	if((current.param->flags & TREECC_PARAM_TRIGGER) != 0)
	{
		current.trigger = current.trigger->next;
	}
	current.param = current.param->next;
	return current;
}

static void WriteCaseParameters(TreeCCContext *context, TreeCCStream *stream,
								const TreeCCOperationCase *operCase)
{
	CaseParam item;
	for(item = FirstCaseParam(operCase); item.param != 0;
		item = NextCaseParam(item))
	{
		if(IsNodeTrigger(context, item.param))
		{
			TreeCCStreamPrint(stream, MAYBE_UNUSED "%s *%s",
							  item.trigger->node->name, item.param->name);
		}
		else
		{
			WriteParameter(stream, MAYBE_UNUSED, item.param);
		}
		TreeCCStreamPrint(stream, "%s", item.param->next ? ", " : "");
	}
}

static void GenCaseFunc(TreeCCContext *context, TreeCCStream *stream,
						TreeCCOperationCase *operCase, int number)
{
	TreeCCStreamPrint(stream, "%sstatic ",
					  operCase->oper->numTriggers > 1 ? MAYBE_UNUSED : "");
	TreeCCCpp17WriteDeclaration(stream, operCase->oper->returnType,
								operCase->oper->name);
	TreeCCStreamPrint(stream, "_%d__(", number);
	WriteCaseParameters(context, stream, operCase);
	TreeCCStreamPrint(stream, ")\n");
	WriteCaseCode(stream, operCase);
	TreeCCStreamPrint(stream, "\n");
}

static void WriteArgument(TreeCCStream *stream, const TreeCCParam *param)
{
	if((param->flags & TREECC_PARAM_TRIGGER) != 0)
	{
		TreeCCStreamPrint(stream, "%s", param->name);
		return;
	}
	TreeCCStreamPrint(stream, "std::forward<");
	TreeCCCpp17WriteMovableType(stream, param->type);
	TreeCCStreamPrint(stream, ">(%s)", param->name);
}

static void GenCaseCall(TreeCCContext *context, TreeCCStream *stream,
						TreeCCOperationCase *operCase, int number, int level)
{
	CaseParam item;
	Indent(stream, level * 2 + 3);
	TreeCCStreamPrint(stream, "return %s_%d__(", operCase->oper->name, number);
	for(item = FirstCaseParam(operCase); item.param != 0;
		item = NextCaseParam(item))
	{
		if(IsNodeTrigger(context, item.param))
		{
			TreeCCStreamPrint(stream, "static_cast<%s *>(%s__)",
							  item.trigger->node->name, item.param->name);
		}
		else
		{
			WriteArgument(stream, item.param);
		}
		TreeCCStreamPrint(stream, "%s", item.param->next ? ", " : "");
	}
	TreeCCStreamPrint(stream, ");\n");
}

static void WriteTypedTriggers(TreeCCContext *context, TreeCCStream *stream,
							   const TreeCCOperationCase *operCase, int indent)
{
	CaseParam item;
	for(item = FirstCaseParam(operCase); item.param != 0;
		item = NextCaseParam(item))
	{
		if(IsNodeTrigger(context, item.param))
		{
			const char *type = item.trigger->node->name;
			const char *name = item.param->name;
			Indent(stream, indent);
			TreeCCStreamPrint(stream,
							  MAYBE_UNUSED "%s *%s = "
										   "static_cast<%s *>(%s__);\n",
							  type, name, type, name);
		}
	}
}

static void GenCaseInline(TreeCCContext *context, TreeCCStream *stream,
						  TreeCCOperationCase *operCase, int level)
{
	WriteTypedTriggers(context, stream, operCase, level * 2 + 3);
	WriteCaseCode(stream, operCase);
	if(!strcmp(operCase->oper->returnType, "void"))
	{
		Indent(stream, level * 2 + 3);
		TreeCCStreamPrint(stream, "return;\n");
	}
}

static void GenCaseSplit(TreeCCContext *context, TreeCCStream *stream,
						 TreeCCOperationCase *operCase, int number, int level)
{
	const TreeCCParam *param;
	Indent(stream, level * 2 + 3);
	TreeCCStreamPrint(stream, "return %s_split_%d__(", operCase->oper->name,
					  number);
	for(param = operCase->oper->params; param != 0; param = param->next)
	{
		if(IsNodeTrigger(context, param))
		{
			TreeCCStreamPrint(stream, "%s__", param->name);
		}
		else
		{
			WriteArgument(stream, param);
		}
		TreeCCStreamPrint(stream, "%s", param->next ? ", " : "");
	}
	TreeCCStreamPrint(stream, ");\n");
}

static void GenEndCase(TreeCCContext *context, TreeCCStream *stream, int level)
{
	Indent(stream, level * 2 + 2);
	TreeCCStreamPrint(stream, "}\n");
	Indent(stream, level * 2 + 2);
	TreeCCStreamPrint(stream, "break;\n\n");
}

static void GenEndSwitch(TreeCCContext *context, TreeCCStream *stream,
						 int level)
{
	Indent(stream, level * 2 + 2);
	TreeCCStreamPrint(stream, "default: break;\n");
	Indent(stream, level * 2 + 1);
	TreeCCStreamPrint(stream, "}\n");
}

static void GenExit(TreeCCContext *context, TreeCCStream *stream,
					TreeCCOperation *oper)
{
	if(ThrowsWithoutCase(oper))
	{
		TreeCCStreamPrint(stream, "\tthrow std::logic_error(\"");
		WriteQualifiedName(stream, oper->className, oper->name);
		TreeCCStreamPrint(stream, ": no case matches the arguments\");\n");
	}
	else if(oper->numTriggers > 0)
	{
		TreeCCStreamPrint(stream, "\treturn ");
		TreeCCStreamCode(stream, oper->defValue);
		TreeCCStreamPrint(stream, ";\n");
	}
	TreeCCStreamPrint(stream, "}\n\n");
}

static TreeCCNonVirtual const NonVirtualFuncs = {
	GenBoundary,
	GenEntry,
	GenSplitEntry,
	GenSwitchHead,
	GenSelector,
	GenEndSelectors,
	GenCaseFunc,
	GenCaseCall,
	GenCaseInline,
	GenCaseSplit,
	GenEndCase,
	GenEndSwitch,
	GenExit,
	GenBoundary,
};

void TreeCCCpp17ImplementNonVirtuals(TreeCCContext *context)
{
	TreeCCGenerateNonVirtuals(context, &NonVirtualFuncs);
}

#ifdef __cplusplus
};
#endif
