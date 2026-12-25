# Names that are no longer offered

What answers a name the library withdrew is here, one file for each release that withdrew any: `1.4.c` holds what 1.4.0
replaced. A new link does not find such a name; an image that was built with it is bound to it as before.

A definition calls what is current and adds nothing of its own. It is written under a name of its own and states the
name it answers and the node that name was first offered by; the ledger line of the name gains its successor and the
version that withdrew it ([The ledger](https://github.com/openkal-org/openkal-image/blob/main/docs/abi.md)):

```c
/* abi/names.txt:  scale  c  1.0.0  scale_by  1.4.0 */
__attribute__((visibility("default"))) int scale_1_0(int x) { return scale_by(x, 1); }
__asm__(".symver scale_1_0, scale@LIBOKRT_1.0, remove");
```

No release has withdrawn a name yet. The build compiles `compat/*.c` once there is one (`sources` in `mcpp.toml`).
