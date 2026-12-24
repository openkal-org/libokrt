# libokrt

The C and C++ standard library of the [openkal](https://github.com/openkal-org/openkal) platform:
one image for each architecture, the same on every system that has `okrun`. It is to openkal
programs what glibc and libstdc++ are to Linux programs.

| Form | File | For |
|---|---|---|
| shared | `libokrt-1.okso` | programs, libraries and plugins that pass C++ objects and exceptions to one another |
| static | `libokrt.a` | a program that carries its own copy |

| Part | Source |
|---|---|
| C library | musl, through [openkal-musl](https://github.com/openkal-org/openkal-musl) |
| C++ library, exceptions, type information | libc++, libc++abi and libunwind, through [openkal-llvm-runtime](https://github.com/openkal-org/openkal-llvm-runtime) |
| allocator | mimalloc |

It imports openkal's `kal_*` and the loader's operations, and nothing of any system.

## Compatibility

From 1.0.0 on, a program built against one release runs on every later one. A name that is replaced
keeps serving the programs that use it and is not offered to new ones. A change that cannot be
forwarded takes a new file name, and the newest package carries every major version.

## Status

Before the first release: there is nothing to install yet.

## License

Apache-2.0. musl, LLVM and mimalloc keep their own licenses.
