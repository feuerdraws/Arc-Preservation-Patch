# Arc Preservation Patch

A small, version-targeted preservation project for **Arc for Windows 1.137.1.2 (x64)**.

The first milestone is a read-only native inventory probe. The authentication bypass is not implemented yet: Arc's actual signed-out startup gate must be identified in this exact build before attempting a patch. Dia's native patch cannot simply be transplanted into Arc.

## Target

`C:\Program Files\WindowsApps\TheBrowserCompany.Arc_1.137.1.2_x64__ttt1ap7aakyb4\Arc.exe`

## Scope

- Preserve the locally functional Arc application and interface.
- Do not attempt to restore Arc Max, account services, cloud sync, or Chromium security updates.
- Do not modify Arc's installed package files or browser profile.
- Keep any eventual patch process-local, reversible, version-validated, and fail-closed.

## Status

Initial project setup. Authentication research and the actual bypass remain future work.

The intended result is a preservation build, **not a secure modern daily browser**.
