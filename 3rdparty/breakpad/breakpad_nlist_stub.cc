/*
 * libcrashreporter-qt
 *
 * Copyright (C) 2026  ownCloud GmbH
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

// Replaces Breakpad's src/client/mac/handler/breakpad_nlist_64.cc, which is
// not built (it is under the Apple Public Source License).
//
// Its only caller is LookupSymbol() in dynamic_images.cc, the fallback that
// reads /usr/lib/dyld's symbol table on macOS before 10.6. On 10.6 and later
// GetDyldAllImageInfosPointer() uses task_info(TASK_DYLD_INFO) instead, and
// HasTaskDyldInfo() is a constant true for any deployment target >= 10.6, so
// the fallback never runs. These definitions only keep the reference linkable.
// They fail as the original does when it cannot read the file (-1), which
// LookupSymbol() turns into "no address".

#include <mach-o/nlist.h>

#include "client/mac/handler/breakpad_nlist_64.h"

int breakpad_nlist(const char* /*name*/,
                   struct nlist* /*list*/,
                   const char** /*symbolNames*/,
                   cpu_type_t /*cpu_type*/)
{
    return -1;
}

int breakpad_nlist(const char* /*name*/,
                   struct nlist_64* /*list*/,
                   const char** /*symbolNames*/,
                   cpu_type_t /*cpu_type*/)
{
    return -1;
}
