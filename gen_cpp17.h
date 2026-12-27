/*
 * gen_cpp17.h - Parts of the C++17 generator.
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

#ifndef _TREECC_GEN_CPP17_H
#define _TREECC_GEN_CPP17_H

#include "info.h"

#ifdef __cplusplus
extern "C" {
#endif

void TreeCCCpp17WriteMovableType(TreeCCStream *stream, char *type);

void TreeCCCpp17WriteDeclaration(TreeCCStream *stream, char *type,
								 const char *name);

void TreeCCCpp17WriteMovableDeclaration(TreeCCStream *stream, char *type,
										const char *name);

void TreeCCCpp17NameParameters(TreeCCContext *context);

int TreeCCCpp17SourceThrows(const TreeCCContext *context,
							const TreeCCStream *source);

void TreeCCCpp17DeclareVirtuals(TreeCCContext *context, TreeCCNode *node);

void TreeCCCpp17ImplementVirtuals(TreeCCContext *context, TreeCCNode *node);

void TreeCCCpp17DeclareNonVirtuals(TreeCCContext *context);

void TreeCCCpp17ImplementNonVirtuals(TreeCCContext *context);

#ifdef __cplusplus
};
#endif

#endif
