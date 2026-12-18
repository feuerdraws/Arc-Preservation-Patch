# Implementation notes

## Current milestone

The current executable is a **read-only inventory probe**. It records the target executable's SHA-256, version resource, PE machine/type metadata, entry point, and section table. It also inventories packaged EXE, DLL, and WINMD files and records their file versions and hashes.

It does not launch Arc, attach to a process, inspect browser profile data, or modify anything.

## Why the authentication patch is not guessed

The DiaTweaks sign-in work is useful architectural research, but Arc is a separate application with its own Swift/WinUI types, startup path, and authentication integration. A patch copied or adapted by name alone would be guesswork.

Before implementing any bypass, the exact Arc build needs to be inspected to identify the signed-out startup gate and its relevant control flow. Any future patch must validate the executable build and patch-site bytes, make only narrowly scoped process-memory changes, verify the result, and fail closed when the expected layout is absent.

## Preservation boundaries

- Target only Arc for Windows 1.137.1.2 x64 initially.
- Do not patch the installed MSIX package on disk.
- Do not read, export, or alter cookies, passwords, tokens, or other profile secrets.
- Do not claim to restore Arc Max, cloud sync, account services, or Chromium security updates.
- A preserved old Chromium build is a historical/local-use artefact, not a safe modern daily browser.

## Next research step

Run the probe on the target installation and retain its report. The report gives us a reproducible build fingerprint and package inventory before any reverse-engineering work begins.
