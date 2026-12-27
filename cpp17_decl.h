/*
 * cpp17_decl.h - Parse C++17 declarators in "treecc" input files.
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

#ifndef _TREECC_CPP17_DECL_H
#define _TREECC_CPP17_DECL_H

#include "system.h"
#include "input.h"
#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
	char *type;
	char *className;
	char *name;
	int isMutable;
} TreeCCCpp17Decl;

TreeCCCpp17Decl TreeCCCpp17ParseField(TreeCCInput *input);

TreeCCCpp17Decl TreeCCCpp17ParseParameter(TreeCCInput *input);

TreeCCCpp17Decl TreeCCCpp17ParseOperation(TreeCCInput *input);

void TreeCCCpp17CheckNodeByValue(TreeCCContext *context, const char *type,
								 char *filename, long linenum);

#ifdef __cplusplus
};
#endif

#endif
