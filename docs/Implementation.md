# What runs on the StickS3

**The trainer is written in Blood. The firmware also contains C, Xtensa assembly and GCC runtime helpers.** The port adapts the original Rust game. This public source package contains no Rust source files or templates.

| Component | Implementation |
| --- | --- |
| Game and interface | [src](../src) contains 45 Blood files including tests. The engine, strategy, expected values, drills, studies, session analysis, menus and pixel rendering run in Blood. |
| Application and board | [app.c](../app.c) connects five Blood functions to the board. [device](../device) contains C for clock setup, display, input, USB and sound. [runtime.c](../runtime.c) handles Blood call boundaries and traps. |
| Startup and dependencies | [boot.S](../device/boot.S) supplies Xtensa startup, vectors and the application descriptor. It embeds a private bank of supplied fonts, sprites, sound and study data. [sticks3.ld](../device/sticks3.ld) places sections in memory. GCC links arithmetic helpers from `libgcc.a`. |
| Build and preview | Bash and Python coordinate the build. The [browser shell](../tools/preview.html) uses HTML, CSS and JavaScript. Blood 0.0.22 emits WebAssembly for the browser preview and 32-bit LLVM intermediate code for the board. [lower.py](../lower.py) uses LLVM from host Rust 1.93.0 and Espressif’s `rust-lld` to produce native Xtensa code. The device executes that code directly. |
| Public tests | Blood unit tests cover game logic. The [board harness](../test/board/README.md) compiles C against simulated peripherals. [Installer tests](../test/install.py) exercise Python and esptool against synthetic flash. These run without a board. |

## Source inventory

The v1.0.0 public package contains **46 `.blood` files totaling 315,435 bytes** including [package.blood](../package.blood) and 45 files under `src`. [Validation results](Validation.md) also report comparisons with the original game conducted separately. Only the public tests listed above are included here.

The repository preserves the source extensions and uses no language overrides. GitHub’s [language statistics](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-repository-languages) depend on which files Linguist recognizes and [counts](https://github.com/github-linguist/linguist/blob/main/docs/how-linguist-works.md). The resulting percentages can include tooling and test files. To see what goes into the device image, check the actual link below.

## Reproduce the three checks

Follow [Toolchain.md](Toolchain.md) to set the environment, verify the authorized source and prepare local tools. Run from the directory containing `package.blood`. Use fresh private build directories for an independent rebuild. No board or network connection is needed once those inputs are available.

```bash
python3 -B tools/check_tools.py --tests
bash build.sh
python3 -B tools/check_link.py
```

[check_link.py](../tools/check_link.py) uses `BUILD`, `BLOOD_DEVICE_OUT` and the Xtensa tools selected by `CROSS_COMPILE` or `BLOOD_ESP_TOOLS`. The v1.0.0 release passed all three checks.

1. **Source.** The checker counts Blood files, rejects Rust sources, templates and package manifests, then reads the Blood exports and checks the expected [build](../build.sh) and [link](../device/build.sh) recipes.
2. **Build.** The manifest, generated C header, WebAssembly, LLVM output and native object agree on `bj_boot`, `bj_colors`, `bj_step`, `bj_draw` and `bj_focus`. The WebAssembly module has no imports.
3. **Linked firmware.** The unstripped executable retains 218 internal Blood trainer functions and five Blood exports. Six Xtensa call instructions in the C bridge target those exports. The link map lists eight objects and `libgcc.a`. No Rust game, Rust standard library or unresolved symbols appear in the link. The checker verifies [release hashes](../release.lock.json) and compares all four loaded image segments with the executable, accounting for the ELF digest inserted by esptool.

These counts describe this build. Optimization can inline or discard functions. They do not measure language percentages. The audit trusts the local tools, build records and release lock. A fresh rebuild connects the checked sources to those records. This check cannot identify the firmware running on a connected device, establish behavior parity or grant redistribution rights. See [Validation.md](Validation.md) and [NOTICE.md](../NOTICE.md).
