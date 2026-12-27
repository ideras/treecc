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

#ifdef __cplusplus
extern "C" {
#endif

static void WriteHeaderStart(TreeCCStream *stream)
{
	TreeCCStreamHeaderTop(stream);
	TreeCCStreamPrint(stream, "\n#include <memory>\n\n");
}

static void WriteSourceStart(TreeCCStream *stream)
{
	TreeCCStreamSourceTop(stream);
	TreeCCStreamPrint(stream, "\n");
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
			WriteSourceStart(stream);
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

void TreeCCGenerateCpp17(TreeCCContext *context)
{
	TreeCCStream *header = context->commonHeader;
	if(!header)
	{
		header = context->headerStream;
	}
	WriteStreamStarts(context);
	DeclareOwnerTemplate(context, header);
	WriteStreamEnds(context);
}

#ifdef __cplusplus
};
#endif
