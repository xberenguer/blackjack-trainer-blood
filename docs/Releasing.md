# Building and releasing Blackjack Trainer in Blood

## What runs automatically

The [browser workflow](../.github/workflows/web.yml) compiles the game on an ARM64 Linux runner. It checks the pinned compiler, Blood tests, board simulations, game startup, player controls and recovery from invalid downloads. After a successful run on main, GitHub Pages receives only the player, its WebAssembly module and runtime notices. The deployment check compares the public HTML and game bytes with the build.

The [firmware workflow](../.github/workflows/firmware.yml) checks each pull request and every push to main. The job verifies the toolchain, builds both images, checks them against [release.lock.json](../release.lock.json), examines both link maps and runs installer and packaging tests. This process has no access to a serial device.

## Publish a version

1. Choose a new three-part version. Update both menu labels, the application descriptor and verification code, tests, pinned output hashes, recovery pins and [release notes](../CHANGELOG.md). Record the hardware checks actually performed. Review the [notices](../NOTICE.md) for the intended distribution.
2. Verify the candidate locally using the [toolchain guide](Toolchain.md) and the offline steps below. Push the reviewed commit to main. Wait for **native**, **deploy** and **firmware** to pass on that exact commit.
3. Open [Firmware and flasher release](https://github.com/xberenguer/blackjack-trainer-blood/actions/workflows/firmware.yml). Choose **Run workflow** on main and select **Publish the verified two-device version**. The default run only builds and tests. Publishing repeats the build, checks the source revision, verifies all six files and creates a new GitHub release. Existing version tags are protected against replacement by the release script.
4. The [website synchronizer](https://github.com/xberenguer/website/actions/workflows/release-sync.yml) polls for stable releases on its schedule. To start a check immediately, run that workflow on main with project `blackjack-blood`. Only the website signs the catalog. Signing credentials stay in the website environment.
5. Check [both device choices](https://xn--sg8hhb.ws/flasher/?project=blackjack-blood), their offered versions, [the browser game](https://xberenguer.github.io/blackjack-trainer-blood/) and the live deployment results. A completed software check makes no claim about a physical board. Use the [validation report](Validation.md) for that scope.

## Reproduce a release locally

From a clean checkout, follow [Toolchain.md](Toolchain.md) to set `BLOOD_ESP_TOOLS`, `SUPPLIED` and the Blood compiler path. The original public [StickS3 installer](https://github.com/xberenguer/blackjack-trainer/releases/tag/v0.12.24) supplies the verified first 64 KiB. The original application is discarded. Set `STOCK` to that installer's path. Use a new output directory outside the checkout.

```bash
bash tools/build_release.sh "$BLOOD_ESP_TOOLS/verified-build" "$STOCK"
python3 -B tools/firmware_release.py --verify "$BLOOD_ESP_TOOLS/verified-build/release"
```

The six files are the StickS3 application, its installation image, the Waveshare application, `flasher-release.json`, `SHA256SUMS` and `FIRMWARE-NOTICES.txt`. The installer enforces different layouts for the two boards. Never supply a board readback or a backup as a release input. Keep the generated directories outside Git. The manifest binds the package to the full source commit.

A failed sync retains the last verified release. Correct the release inputs and publish a new version for changed firmware. Retain old tags and recovery material.
