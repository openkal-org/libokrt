# libokrt

The C and C++ standard library of the [openkal](https://github.com/openkal-org/openkal) platform:
one image for each architecture, the same on every system that has `okrun`. It is to openkal
programs what glibc and libstdc++ are to Linux programs.

| Form | File | For |
|---|---|---|
| shared | `libokrt.okso` | programs, libraries and plugins that pass C++ objects and exceptions to one another |
| static | `libokrt.a` | a program that carries its own copy |

| Part | Source |
|---|---|
| C library | musl, through [openkal-musl](https://github.com/openkal-org/openkal-musl) |
| C++ library, exceptions, type information | libc++, libc++abi and libunwind, through [openkal-llvm-runtime](https://github.com/openkal-org/openkal-llvm-runtime) |
| allocator | mimalloc |

It imports openkal's `kal_*` and the loader's `oki_*`, and nothing of any system.

## Use

`mcpp build --target openkal` takes it from the platform: the static form for a program, the
shared one for a library, and places `libokrt.okso` beside what it builds with the shared one.
`xlings install libokrt` brings the shared form for the programs xlings installs that were built
with it: their `lib/<arch>` leads to it, and an update of this package reaches all of them. A
program carried by hand finds it beside itself, or in a directory `OKRUN_PATH` names, such as
`<xlings home>/abi/openkal-<arch>`.

## Compatibility

What was built with one release runs with every later one ([docs/abi.md](docs/abi.md)). A name that
is replaced keeps serving the programs that use it and is not offered to new ones.

## Build

```bash
mcpp build --release --target x86_64-openkal    # the library, and both packages beside it
```

## License

Apache-2.0. musl, LLVM and mimalloc keep their own licenses.
