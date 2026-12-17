/* Copyright (c) 2026 hors<horsicq@gmail.com>. SPDX-License-Identifier: MIT */
#include "app.h"

const xxfv_app cxmsdosviewer_app = {
    "CXMSDOSViewer",
    "cxmsdosviewer",
    CXMSDOSVIEWER_VERSION,
    "MS-DOS (MZ executable) viewer",
    "msdos",
    "Pages: DOS header, relocations, load module, entry point, overlay, secondary\n"
    "header pointer (NE/LE/LX/PE), header data; and the generic pages (memory map,\n"
    "strings, entropy, hashes, hex, disassembly at the entry point, structures).\n"
    "A file that is not MS-DOS opens with the generic pages."};