/*
 * treecc source location routines for C++17.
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
 *
 * As a special exception, when this file is copied by treecc into
 * a treecc output file, you may use that output file without restriction.
 */

void YYNODESTATE::setLocation(const std::string &filename, long linenum)
{
	if(!yy__filename || *yy__filename != filename)
	{
		yy__filename = std::make_shared<const std::string>(filename);
	}
	yy__linenum = linenum;
}

std::shared_ptr<const std::string> YYNODESTATE::currFilename() const
{
	return yy__filename;
}

long YYNODESTATE::currLinenum() const
{
	return yy__linenum;
}
