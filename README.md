<div align="center">

# Processik

A process manager for the terminal, written in C — see what is running on
your machine and how much CPU and memory each process uses, on macOS and Linux.

[![C](https://img.shields.io/badge/C17-A8B9CC?logo=c&style=flat&colorA=000000&colorB=000000)](https://en.cppreference.com/w/c/17)
[![macOS](https://img.shields.io/badge/macOS-000000?logo=apple&style=flat&colorA=000000&colorB=000000)](https://www.apple.com/macos)
[![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&style=flat&colorA=000000&colorB=000000)](https://kernel.org)
[![CI](https://img.shields.io/github/actions/workflow/status/chertik77/Processik/code-quality.yml?branch=main&label=CI&logo=githubactions&style=flat&colorA=000000&colorB=000000)](https://github.com/chertik77/Processik/actions/workflows/code-quality.yml)
[![License](https://img.shields.io/github/license/chertik77/Processik?style=flat&colorA=000000&colorB=000000)](./LICENSE)

</div>

```
    PID    CPU%    MEMORY  NAME
   1262     6.6     65.3M  Terminal
   1490     5.6    295.2M  Safari
   1088     1.2     34.3M  Finder
    912     0.4      2.6M  zsh
    630       -         -  WindowServer
```

## Features

- **Process Listing:**
  Every running process with its PID and name, read straight from the
  operating system — `libproc` on macOS and the `/proc` filesystem on Linux.

- **CPU Usage:**
  Measured the way htop does it: two samples of each process's CPU time one
  second apart, divided by the time that passed. Reported per core, so a
  process busy on two cores shows 200%.

- **Memory Usage:**
  Resident memory — the RAM a process actually occupies — shown in
  human-readable units such as `4.0K`, `65.3M` or `1.5G`.

- **Sorting:**
  Order the list by CPU (the default, busiest first), memory, PID or name.
  Processes whose usage the system won't report always sort last, and ties
  are broken by PID so the order is stable.

- **Cross-Platform Core:**
  Everything OS-specific lives behind a small platform interface, so the
  process model, CPU math and output are shared between macOS and Linux and
  only one file per system talks to the kernel.

- **Built to Be Safe:**
  Compiled as strict C17 with an extensive warning set treated as errors,
  linted with clang-tidy, and run under AddressSanitizer and
  UndefinedBehaviorSanitizer in CI on every change.

## Getting Started

You need macOS or Linux, a C17 compiler (clang or gcc) and `make`.

```sh
git clone https://github.com/chertik77/Processik.git
cd Processik
make
./build/processik
```

To install it on your `PATH`:

```sh
sudo make install               # into /usr/local/bin
make install PREFIX=~/.local    # or into ~/.local/bin, no sudo
```

Remove it again with `make uninstall` (using the same `PREFIX`).

## Usage

```
Usage: processik [options]

Show running processes with their CPU and memory usage.

Options:
  -s, --sort KEY  Sort by cpu (default), memory, pid or name
  -h, --help      Show this help and exit
  -V, --version   Show the version and exit
```

```sh
processik                 # busiest processes first
processik --sort memory   # biggest memory users first
processik -s name         # alphabetical
```

On macOS the kernel only reports CPU and memory for your own processes, so
other users' processes show `-`. Run `sudo processik` to see everything. Linux
shows every process without extra permissions.

## Development

| Command        | Description                                              |
| -------------- | -------------------------------------------------------- |
| `make`         | Optimised build in `build/`                              |
| `make run`     | Build and run                                            |
| `make debug`   | Build with AddressSanitizer and UBSan in `build/debug/`  |
| `make format`  | Format the code with clang-format                        |
| `make lint`    | Lint the code with clang-tidy                            |
| `make check`   | Lint, build and verify formatting — what CI runs         |
| `make clean`   | Remove `build/`                                          |

Formatting and linting use clang-format and clang-tidy 23
(`brew install clang-format llvm` on macOS).

```
src/
├── main.c           entry point
├── cli.c            command-line options
├── process.c        process model and CPU usage
├── sort.c           sorting by CPU, memory, PID or name
├── table.c          table output
├── format.c         human-readable sizes
└── platform/
    ├── platform.h   interface each operating system implements
    ├── darwin.c     macOS, via libproc
    └── linux.c      Linux, via /proc
```

## Roadmap

- [x] List processes with PID, CPU and memory usage
- [x] macOS and Linux support
- [x] Sort processes by resource consumption
- [ ] Kill and pause processes
- [ ] Interactive full-screen interface
- [ ] Track resource usage over time

## Languages and Tools

![Languages and Tools](https://skills.syvixor.com/api/icons?i=c,apple,linux,llvm,bash,githubactions,vscode&perline=7)

## License

Released under the [MIT License](./LICENSE) — © 2026 Denys Babych.
