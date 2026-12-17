# CXMSDOSViewer

Viewer for MS-DOS MZ executables, including overlays and packed DOS programs. Read-only; the file is never changed.

| Program | Use |
|---|---|
| `cxmsdosviewer` | console |
| `cxmsdosviewer-tui` | terminal window |
| `cxmsdosviewer-gui` | desktop window |

## What it shows

- DOS header and relocations.
- Load module, entry point (CS:IP), overlay.
- Pointer to a following NE/LE/LX/PE header.

Every file also gets the common pages: memory map, imports, exports, resources,
symbols, strings, entropy, hashes, hex, disassembly and structures.
A file of another format opens with the common pages only.

## Console

```
cxmsdosviewer --info program.exe
cxmsdosviewer --list program.exe
cxmsdosviewer --show "DOS header" program.exe
cxmsdosviewer --disasm entry program.exe
cxmsdosviewer --extract "DOS header" -o out.bin program.exe
```

Add `--json` for JSON output. `--help` lists all options.

Exit codes: 0 ok, 1 not a MSDOS file, 2 wrong options, 3 read or page error.

## Windows

Page tree on the left, selected page on the right. Open a file with Ctrl+O,
by drag and drop, or on the command line.

| Key | Action |
|---|---|
| Ctrl+O / Ctrl+R | open / recent files |
| F5 | reload |
| Ctrl+F, F3 | find |
| Ctrl+H / Ctrl+D | hex / disassembly of the selected row |
| Ctrl+S | save the selected bytes |
| Ctrl+Q | quit |

## Build

For a Git checkout, run `git submodule update --init` before configuring.

Needs CMake 3.21+ and the sibling `_mylibs` folders.

```
cmake --preset windows-msvc-x64
cmake --build --preset windows-msvc-x64
ctest --preset windows-msvc-x64
```

Or use `build.bat test` (MSVC) or `build_mingw.bat test` (MinGW) in
`F:\ownCloud_build\CXMSDOSViewer`.

## Tests

The tests in `private_tests` use five real DOS programs (relocations, overlay, PKLITE, LZEXE, TLINK). They check the pages against an
independent reader, run every console option, open damaged copies, and walk
every page in the GUI and TUI.

License: MIT.
