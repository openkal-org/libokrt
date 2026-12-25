# What libokrt promises

A program, a library or a plugin built with one release of libokrt runs with every later release, unchanged. This
document states what that consists of and how a release is held to it. The rule and its form of record, the ledger, are
openkal-image's ([The ledger](https://github.com/openkal-org/openkal-image/blob/main/docs/abi.md)); this library's ledger
is `abi/`.

## The two forms

| | shared | static |
|---|---|---|
| File | `libokrt.okso` | `libokrt.a` |
| Architectures | x86_64, aarch64 | x86_64, aarch64, i686 |
| Contents | the names of the ledger, under their version nodes | the same objects |
| An image that uses it | is bound to the one image of the process | carries what it uses, and exports none of it but what the runner reads (`__okrun_snapshot`) |
| Holds itself | `libokrt_image.a`: its entry, `atexit`, `at_quick_exit`, `pthread_atfork`, its end, the compiler's routines | — |

Both are one compile of one source, so a program is the same whichever it takes. Two copies of the library in one
process do not share memory, streams or exceptions: what passes C++ objects between images takes the shared form.

**The shared form has one name for good.** Which release a file is, is in the file: the version nodes of its names, which
a runner compares before an image runs, and the release itself, which `okld inspect libokrt.okso` prints. The images of
a process may have been built with different releases; one file serves them all, and they share its heap, its streams
and its exceptions.

## The promise

| Fact | Record | Where it is held |
|---|---|---|
| names, functions and objects | `abi/names.txt` | nothing removed; a name withdrawn keeps serving what was built with it |
| types of the C headers, and the standard's C++ types | `abi/layouts*.txt` | size, alignment and the place of each field do not change |
| virtual tables | `abi/tables.txt` | the entries and their order do not change |
| integer constants of the C headers | `abi/constants*.txt` | the values do not change |
| what it needs of a runner | `abi/requires.txt` | nothing added: a runner that ran it runs the next one |

Layouts and constants are measured with the compiler of the build, for each architecture: every C header the package
carries, one by one, and the C++ types of `abi/types.list`, by the names a program uses.

These conventions are part of it as well:

| Convention | Value |
|---|---|
| thread-local variables | emulated; `__emutls_get_address` is this library's alone |
| identity of a type | by its name; a type of an unnamed namespace, by its address |
| libc++'s ABI | version 1, without the options that change a layout |
| the compiler's ABI | Clang's of version 23 |
| stack protection | the variable `__stack_chk_guard` |
| widths | `wchar_t` 32 bits, `time_t` 64 bits, `long double` as the architecture's convention states |

Not promised: a name that is not in the ledger, the internals a header declares with a leading `__` for itself, the
contents of `libokrt.a` by member, and the shared form for i686, which does not exist.

## Allocation functions

`operator new` and `operator delete`, `malloc` and its companions (`abi/replaceable.list`) may be defined by a program.
They then serve its whole process: the library and every image allocate and release with the program's. A program
that calls the library's own finds it by `dlsym(RTLD_NEXT, "malloc")`.

## Versions

- A **patch** release changes no name.
- A **minor** release adds names. Each belongs to the node `LIBOKRT_<major>.<minor>` that first had it, the linker writes
  the nodes an image uses into it, and a runner compares them before the image runs:
  `app.oke: it needs LIBOKRT_1.4 of libokrt.okso, and the one found provides up to LIBOKRT_1.2`.
- **No release takes anything away.** A name that is given another meaning gets a second definition under the node of
  that release, and what was built before keeps the first. A type, a constant or a convention of new builds that
  differs from the former is added beside it: the C functions that use it have such second definitions, and C++ has
  another inline namespace, whose names are others. A change that cannot be made in this way is not made.

What answers a withdrawn name is in `compat/`, calls what is current, and adds nothing.

## A release

1. `tools/dist.sh` builds the library for the three architectures and puts its packages together in `dist/`: a build
   links the names of the ledger and splits the debug information off by build identity (`<build>/debug`).
2. `tests/build.sh <arch>` builds the test images over `dist/`, and `tools/ledger.sh check <arch>` holds the ledger to
   the library, to the headers a program sees, and to the ledger of the release before.
3. `tests/run.sh` runs the images on every system, with this library and with a later one that is made for the test
   (`tests/versions`), and `tests/earlier.sh` those of every earlier release with this library.
4. `.github/workflows/release.yml` attaches the two packages, the test images and the debug information.
