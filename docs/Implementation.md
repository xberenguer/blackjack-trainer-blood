# What runs on the StickS3 and Waveshare 1.75C

**The trainer is written in Blood. The firmware also contains C, Xtensa assembly and GCC runtime helpers.** The port adapts the original Rust game. This public source package contains no Rust source files or templates.

| Component | Implementation |
| --- | --- |
| Game and interface | [src](../src) contains 46 Blood files including tests. The engine, strategy, expected values, drills, studies, session analysis, menus and pixel rendering run in Blood. |
| Application and board | [app.c](../app.c) connects six Blood exports to the board. [runtime.c](../runtime.c) handles Blood call boundaries and traps. The five C files in [device](../device) handle CPU setup, external memory, display, input, USB and audio. |
| Startup and dependencies | [boot.S](../device/boot.S) supplies Xtensa startup, vectors and the application descriptor. It embeds a private bank of supplied fonts, sprites, sound and study data. [sticks3.ld](../device/sticks3.ld) places sections in memory. GCC links arithmetic helpers from `libgcc.a`. |
| Build and preview | Bash and Python coordinate the build. The [browser shell](../tools/preview.html) uses HTML, CSS and JavaScript. Blood 0.0.22 emits WebAssembly for the browser preview and 32-bit LLVM intermediate code for the board. [lower.py](../lower.py) uses LLVM from host Rust 1.93.0 and Espressif’s `rust-lld` to produce native Xtensa code. The device executes that code directly. |
| Public tests | Blood unit tests cover game logic. The [board harness](../test/board/README.md) compiles C against simulated peripherals. [Installer tests](../test/install.py) exercise Python and esptool against synthetic flash. These run without a board. |

## Source inventory

This working revision contains **55 `.blood` files totaling 398,564 bytes** including [package.blood](../package.blood), 46 files under `src` and eight [round display modules](../waveshare/src). [Validation results](Validation.md) also report comparisons with the original game conducted separately. Only the public tests listed above are included here.

The repository preserves the source extensions and uses no language overrides. GitHub’s [language statistics](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/about-repository-languages) depend on which files Linguist recognizes and [counts](https://github.com/github-linguist/linguist/blob/main/docs/how-linguist-works.md). The resulting percentages can include tooling and test files. The checks below show which components enter the firmware image.

## Round build

The [Waveshare build](../waveshare/README.md) stages the shared game with the round modules and the [board bindings](../waveshare/device). The source check compares all 72 staged inputs before the link audit. The host build exports the six common entry points plus `bj_round`. The native linker omits the unused `bj_colors` picker and retains 270 internal Blood functions and six exports. The bridge calls the exports at seven sites. The DMA audio buffer gets three additional refill points in `rd_sprite`, `rd_text` and `rd_band`. The round display requires working external memory for two independent 466 × 466 buffers.

## Study workspace

The [study service](../src/study_service.blood) uses 135,168 32-bit words (528 KiB) for samples, sorting and a report under construction. The browser reserves this directly. The [external RAM driver](../device/psram.c) checks a 2 MiB region before handing it to the board application. If setup fails, the [fallback](../src/study_runner.blood) replays sessions in smaller batches. The fallback has different progress timing. See [coverage](Coverage.md) for the tested paths.

## Reproduce the checks

Follow [Toolchain.md](Toolchain.md) to set the environment, verify the authorized source and prepare local tools. Run from the directory containing `package.blood`. Use fresh private build directories for an independent rebuild. No board or network connection is needed once those inputs are available.

```bash
python3 -B tools/check_tools.py --tests
bash build.sh
python3 -B tools/check_link.py
bash waveshare/build.sh
python3 -B tools/check_link.py --waveshare
```

[check_link.py](../tools/check_link.py) uses `BUILD`, `BLOOD_DEVICE_OUT` and the Xtensa tools selected by `CROSS_COMPILE` or `BLOOD_ESP_TOOLS`. Both builds use the hashes in the release lock. The counts below describe the StickS3.

1. **Source** — The checker counts Blood files, rejects Rust sources, templates and package manifests, and checks the [build](../build.sh) and [link](../device/build.sh) recipes.
2. **Build** — The manifest, generated C header, WebAssembly, LLVM output and native object agree on `bj_boot`, `bj_colors`, `bj_step`, `bj_draw`, `bj_focus` and `bj_study`. The WebAssembly module has no imports.
3. **Linked firmware** — The executable retains 226 internal Blood trainer functions and six Blood exports. The C bridge calls these exports at seven sites, two of which call `bj_step`. The native renderer calls `audio_refill` at two points, in `gfx_image` and `gfx_label_box`, to replenish audio buffers during drawing. The link map lists nine objects from seven C files, assembly and Blood, plus `libgcc.a`. No Rust game, Rust standard library or unresolved symbols appear in the link. The checker verifies [release hashes](../release.lock.json) and all four loaded image segments against the executable, accounting for the ELF digest inserted by esptool.

These counts describe this build. Optimization can inline or discard functions. They do not measure language percentages. The audit trusts the local tools, build records and release lock. A fresh rebuild connects the checked sources to those records. This check cannot identify the firmware running on a connected device, establish behavior parity or grant redistribution rights. See [Validation.md](Validation.md) and [NOTICE.md](../NOTICE.md).
