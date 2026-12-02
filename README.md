# dupefind

[![CI](https://github.com/mranuplaal/dupefind/actions/workflows/ci.yml/badge.svg)](https://github.com/mranuplaal/dupefind/actions/workflows/ci.yml)

A small, dependency-free command-line tool that finds duplicate files by content.
Built with C++20 and CMake, targeting Linux (it also builds on macOS and Windows
because it uses only the standard library).

```
$ dupefind ~/Downloads
2 duplicate groups, 5 files, 1.4 GiB reclaimable.

1.2 GiB  (3 copies)
  /home/u/Downloads/backup-1.iso
  /home/u/Downloads/backup-2.iso
  /home/u/Downloads/copy/backup.iso

220.0 MiB  (2 copies)
  /home/u/Downloads/render.mp4
  /home/u/Downloads/render (1).mp4
```

## Why

`fdupes` and `rmlint` are excellent but large. `dupefind` is ~1,000 lines you can read
in one sitting: a size prefilter, then a streaming 64-bit FNV-1a hash, then grouping.
It never modifies files — it only reports.

## Build

Requirements: CMake 3.20+ and a C++20 compiler (GCC 11+, Clang 14+).

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Install:

```sh
cmake --install build --prefix ~/.local
```

## Usage

```
dupefind [options] [PATH...]

  -h, --help            Show this help and exit
  -V, --version         Show version and exit
  -j, --json            Emit machine-readable JSON
  -v, --verbose         Extra statistics on stderr
      --min-size SIZE   Ignore files smaller than SIZE (e.g. 0, 4k, 10M)
      --hidden          Include dotfiles and dot-directories
      --follow-symlinks Follow symlinks while walking
      --                Treat everything after as paths
```

Exit codes: `0` no duplicates, `1` duplicates found, `2` invalid usage or I/O failure —
so it composes with shell scripts:

```sh
dupefind --json --min-size 1M /srv/data > duplicates.json || echo "found some"
```

With no `PATH`, the current directory is scanned.

## How it works

1. **Collect** — walk each root with `std::filesystem`, skipping symlinks, hidden
   entries (unless `--hidden`), and files below `--min-size`.
2. **Prefilter** — group by exact byte size. A file with a unique size cannot be a
   duplicate, so it is never opened.
3. **Hash** — stream each remaining file through FNV-1a 64 in 64 KiB chunks and group
   by `(size, hash)`.
4. **Report** — sort groups by reclaimable bytes, then emit text or JSON.

FNV-1a is a non-cryptographic hash. For duplicate detection within a trusted directory
that is the right trade-off; do not treat the hash as a security guarantee.

## Layout

```
include/dupefind/   public headers (hash, scanner, report, cli)
src/                implementation + main
tests/              self-contained test harness, run by ctest
.github/workflows/  CI: GCC/Clang, Debug+ASan/UBSan, Release, smoke test
```

## License

MIT — see [LICENSE](LICENSE).
