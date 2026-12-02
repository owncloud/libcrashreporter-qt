/*
 * libcrashreporter-qt
 *
 * Copyright (C) 2026  ownCloud GmbH
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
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

#include <AvailabilityMacros.h>
#include <mach-o/nlist.h>

// The reasoning above holds only where HasTaskDyldInfo() is constant true.
#if !defined(MAC_OS_X_VERSION_MIN_REQUIRED) || MAC_OS_X_VERSION_MIN_REQUIRED < MAC_OS_X_VERSION_10_6
#error "breakpad_nlist_stub.cc needs a macOS deployment target of 10.6 or later"
#endif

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
