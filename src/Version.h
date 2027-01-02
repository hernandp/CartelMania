#pragma once
/*****************************************************************************

    CartelMania
	Copyright(C) 2017 Hernán Di Pietro

	This program is free software : you can redistribute it and / or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.If not, see < http://www.gnu.org/licenses/>.

*****************************************************************************/

// Release builds run build/verstamp.ps1 before compilation.
// Revision counts days since 2017-01-01. Build counts minutes since local midnight.
// Set major and minor here and record the changes in Changelog.md.

#define X_TO_STR(A) #A
#define TO_STR(A) X_TO_STR(A)

#define _REVPLACEHOLDER   212
#define _BUILDPLACEHOLDER 1069

// ---------------------------------------------------------------------------
#define CMANIA_VERSION_MAJOR 0
#define CMANIA_VERSION_MINOR 7
#define CMANIA_VERSION_REV   _REVPLACEHOLDER
#define CMANIA_VERSION_BUILD _BUILDPLACEHOLDER

#define CMANIA_VERSION_STRING TO_STR(CMANIA_VERSION_MAJOR) L"." TO_STR(CMANIA_VERSION_MINOR) L"." TO_STR(CMANIA_VERSION_REV) L"." TO_STR(CMANIA_VERSION_BUILD)
// ---------------------------------------------------------------------------

