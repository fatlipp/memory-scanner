# Memory Scanner

A lightweight, read-only Windows process memory scanner written in C++17. It demonstrates how to enumerate a process's virtual address space, locate runtime values, and narrow down candidate addresses through repeated scans.

## Features
- Scan a target process by its process ID (PID).
- Enumerate committed, writable memory regions.
- Read process memory in 1 MiB chunks.
- Perform exact-value searches and filter candidates by decreasing values.
- Track candidate addresses and their most recently observed values.
- Display candidate counts and addresses through an interactive CLI.
- Support four numeric types: `int32`, `int64`, `float`, and `double`.
- Use read-only process access without code injection or memory modification.

## Requirements

- Windows
- A C++17-compatible compiler
- CMake 3.20 or newer
- Permission to query and read the target process

For a 64-bit target, build the scanner as a 64-bit application.

## Build

From the repository root, using a Visual Studio CMake generator:

```
cmake -S . -B build -A x64
cmake --build build --config Release
```

The executable is generated at:

```text
build/Release/memory_scanner.exe
```

## Usage

Find the PID of your test application in Task Manager and pass it to the scanner together with the expected data type:

```
.\build\Release\memory_scanner.exe 1234 float
```

Replace `1234` with the actual PID.

### Interactive commands

| Command | Description |
| --- | --- |
| `init <value>` | Start a new exact-value scan. |
| `decrease` | Retain candidates whose values decreased since the previous observation. |
| `list` | Display candidate addresses and values. |

### Example

Suppose a test application stores a player's health as a floating-point value initially equal to 100.

1. Run `init 100` to locate matching values.
2. Trigger a health change in the test application.
3. Run `decrease` to filter the candidates.
4. Repeat the observation and filtering until only a small set of candidates remains.
5. Use `list` to inspect the remaining addresses and verify them against the application's state.

Candidate matches are not proof of a variable's identity. Further observations may be necessary.

## How it works

### Initial scan

The scanner opens the target process with query and read permissions, determines the application address range, and enumerates memory regions. Eligible regions are read into a local buffer in chunks and searched for the requested numeric value.

Each match is stored as a candidate consisting of a virtual address and an observed value.

### Subsequent scans

Instead of scanning the entire address space again, the scanner re-reads the addresses in the candidate list. A decreased-value scan retains candidates whose current value is lower than their previously observed value. The stored values of retained candidates are then updated.

### Windows API

| Function | Purpose |
| --- | --- |
| `OpenProcess` | Obtain a process handle with the required access rights. |
| `GetSystemInfo` | Retrieve system information, including application address bounds. |
| `VirtualQueryEx` | Query memory region attributes in the target process. |
| `ReadProcessMemory` | Copy bytes from the target process into a local buffer. |
| `CloseHandle` | Release the process handle. |

## Limitations

- Windows only.
- Scanning is limited to eligible writable memory regions and supported numeric types.
- The target process may modify, relocate, or deallocate memory between reads.
- Exact floating-point comparisons may miss values that differ from the expected representation.
- Candidate addresses represent runtime virtual addresses and are not guaranteed to remain valid across process restarts.
- Access depends on operating-system permissions and target process protections.