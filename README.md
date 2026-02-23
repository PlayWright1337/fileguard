# FileGuard

A production-grade **File Integrity Monitor (FIM)** built in C++ for Windows. FileGuard detects unauthorized modifications to files and directories in real time by computing SHA-256 cryptographic hashes and comparing them against a trusted baseline.

Used in environments requiring compliance with **PCI-DSS**, **HIPAA**, **NIST 800-53**, and **ISO 27001**: server farms, hospitals, financial institutions, and cloud infrastructure.

---

## Features

- SHA-256 cryptographic hashing via Windows CNG (no third-party dependencies)
- Three operating modes: baseline creation, one-shot audit check, real-time monitoring
- Detects: file additions, deletions, modifications, and renames
- Colored, timestamped console output and persistent audit log file
- INI-based configuration
- Integrates into CI/CD pipelines via exit codes (`0` = clean, `1` = violations found)
- Zero external dependencies — uses only Windows APIs and the C++17 standard library

---

## Build

**Requirements:** CMake 3.20+, MSVC 2019/2022 or MinGW-w64, Windows 10+

```bat
cd C:\path\to\fileguard
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

Or with MinGW:

```bat
cmake -B build -G "MinGW Makefiles"
cmake --build build
```

Binary is produced at `build/bin/fileguard.exe`.

---

## Usage

### 1. Create a baseline

Scans a directory recursively, hashes every file with SHA-256, and saves a baseline database.

```bat
fileguard.exe baseline C:\inetpub\wwwroot
```

### 2. Integrity check (one-shot)

Compares current file hashes against the baseline. Exits with code `1` if any violations are found — suitable for scheduled tasks and CI pipelines.

```bat
fileguard.exe check C:\inetpub\wwwroot
```

Example output when tampering is detected:

```
2026-01-15T14:32:01 [ALERT] MODIFIED : C:\inetpub\wwwroot\web.config  sha256=a1b2c3d4...
2026-01-15T14:32:01 [ALERT] ADDED    : C:\inetpub\wwwroot\shell.php   sha256=deadbeef...
✗ Integrity violations detected:
  Modified : 1
  Added    : 1
  Deleted  : 0
```

### 3. Real-time monitor

Watches a directory indefinitely and fires alerts the moment a file-system event occurs. Press `Ctrl+C` to stop.

```bat
fileguard.exe monitor C:\critical\configs
```

---

## Options

| Flag | Default | Description |
|------|---------|-------------|
| `--baseline <path>` | `.fileguard_baseline` | Path to baseline database file |
| `--log <path>` | `fileguard.log` | Path to audit log file |
| `--config <path>` | `fileguard.ini` | Path to INI config file |

---

## Configuration (`fileguard.ini`)

```ini
watch_dir     = C:\inetpub\wwwroot
baseline_path = C:\fileguard\baseline.db
log_path      = C:\fileguard\audit.log
recursive     = true
```

Command-line flags override INI values.

---

## Exit Codes

| Code | Meaning |
|------|---------|
| `0` | All files match the baseline (clean) |
| `1` | Violations detected or unrecoverable error |

---

## Architecture

```
src/
├── main.cpp        CLI entry point, subcommand dispatch
├── logger.h/.cpp   Thread-safe colored logger (INFO/WARN/ALERT/ERROR)
├── hash.h/.cpp     SHA-256 via Windows BCrypt CNG API
├── baseline.h/.cpp Baseline create, load, save, compare
├── monitor.h/.cpp  Real-time watcher via ReadDirectoryChangesW
└── config.h/.cpp   INI config file parser
```

---

## Integration Example (Windows Task Scheduler)

Run an integrity check every hour and log results:

```bat
schtasks /create /tn "FileGuard Hourly" /tr "\"C:\tools\fileguard.exe\" check C:\inetpub\wwwroot" /sc HOURLY /f
```

---

## License

MIT
