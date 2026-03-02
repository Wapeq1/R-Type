# HOWTOBUILD

This project ships with `builder.sh` to configure dependencies and build targets.

## Quick Start

- Full release build (client + server + tools):

```bash
./builder.sh
```

## Common Fast Iterations

- Build only the client, keep the existing build dir, skip dependency installs:

```bash
./builder.sh --client --no-clean --no-deps
```

- Build only the server (incremental):

```bash
./builder.sh --server --no-clean --no-deps
```

- Debug build of the client:

```bash
./builder.sh --client --debug --no-clean --no-deps
```

## Flags

- `--client`: build `rtype_client` only
- `--server`: build `rtype_server` only
- `--offline`: build `rtype_ecs_offline` only
- `--all`: build all targets (default)
- `--debug`: set `CMAKE_BUILD_TYPE=Debug`
- `--release`: set `CMAKE_BUILD_TYPE=Release`
- `--relwithdebinfo`: set `CMAKE_BUILD_TYPE=RelWithDebInfo`
- `--build-type TYPE`: set `CMAKE_BUILD_TYPE` explicitly
- `--no-clean`: keep the existing `build/` directory
- `--clean`: remove `build/` before configuring
- `--no-deps`: skip vcpkg dependency installation
- `--deps`: force vcpkg dependency installation
- `--configure-only`: run CMake configure step only
- `--build-only`: build using the existing `build/` directory
- `-h`, `--help`: show usage

## Notes

- `--no-deps` assumes vcpkg and dependencies were already installed.
- Use `QT_USE_SYSTEM=1` if you want to build against a system Qt instead of vcpkg.

## Windows (builder.bat)

- Full release build (client + server + tools):

```bat
builder.bat
```

- Build only the client, keep the existing build dir, skip dependency installs:

```bat
builder.bat --client --no-clean --no-deps
```

- Build only the server (incremental):

```bat
builder.bat --server --no-clean --no-deps
```

- Debug build of the client:

```bat
builder.bat --client --debug --no-clean --no-deps
```

Notes:
- The script will auto-install Git, CMake, and Visual Studio Build Tools if missing (may require Administrator).
- Supported package managers: winget, Chocolatey, or scoop (it will try to install Chocolatey if none are present).
