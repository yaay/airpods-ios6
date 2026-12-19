# Beta validation

## Host checks

Build from a fresh checkout. Use `sh build.sh` and `(cd dist && shasum -a 256 -c SHA256SUMS)`. Compare both images in build/ against the sample previews in docs/. Inspect the package with `dpkg-deb -I` and `dpkg-deb -c` if available. The Debian archive uses gzip and ustar for older clients. Only files under Library/MobileSubstrate, Library/PreferenceBundles and Library/PreferenceLoader belong in the payload.

## Hardware checks before distribution

Use a clean, recoverable iPad3,4 on 10B329. The other accepted models (iPad3,5, iPad3,6, iPad 3, iPad mini, iPhone 4S, iPhone 5, iPod touch 5) have never been tested: record the model and whether the BTServer check passed. On iPad 3, iPad mini, iPhone 4S and iPod touch 5 the add-on uses the second entry in `tweak-bt/builds.h`, which has never run. On phones, check that the card sits inside the screen with an 8-point margin, that its text is readable, and that the Settings artwork is not clipped. Compare with `sh tools/preview.sh out.png exact 0.6441` and `sh settings/hero-preview.sh out.png 0.762 420`. Have USB access ready, and create `/var/RetroPods/exact-off` to stop the control channel if Bluetooth misbehaves. Keep the developer installation on a different device or preserve a complete rollback path. Do not force an install over it.

- Confirm that no existing HCI log or third-party tweak owns the target paths. Check available space, dependency resolution, USB recovery and Safe Mode before installing.
- Add the candidate flat source in Cydia on iOS 6. Confirm HTTPS, the Release file, Packages.bz2, the displayed version and package checksum. Do not disable certificate validation.
- Install through Cydia. Watch for configuration errors. Confirm one restart of Bluetooth, then respring. Reopen Settings twice and test portrait and landscape.
- Check the card at connection, with a low case and with one bud missing. Test duration, dismissal and disabling the card. Check audio for dropouts and note idle battery drain.
- With the owner's approval, test the three listening modes, edit the shared list, and compare a known starting mode after two holds. A transport receipt alone cannot confirm a stem change.
- Reboot and reconnect. Confirm a clean upgrade and removal, no injected files left, no residual capture and normal Bluetooth audio after removal. Keep unrelated files intact.
- Record hardware, package hash and outcomes. Keep personal data, raw captures and credentials private.

## Distribution

Publish the exact tested .deb and checksum together. The output folder dist/repo is a flat Cydia source. Keep its relative paths intact and serve it over HTTPS at the URL in the landing page. The Release file contains package index checksums. The build does not automatically sign the APT repository. Keep any repository signing key outside the tree and publish its fingerprint separately. Recheck compressed index downloads through the production host before announcement.

## AirPods models

Only AirPods Pro 2 (USB-C) has been tested. For any other model, record:

- whether estimates (≈) and exact levels appear on the card, and whether the drawing matches the model;
- for AirPods Max, whether the single battery value is correct and whether the charging mark is right (the charging bit and the control-channel battery id for headphones are unverified);
- whether each listening mode shown in Settings switches audibly, and whether models without modes show none;
- whether Press and Hold appears only for AirPods Pro 2, Pro 3 and AirPods 4 with noise cancellation.

Stop and remove the package if audio drops out after a mode command. Compare the drawings with `sh tools/preview.sh out.png exact 1 1` (plain AirPods) and `sh tools/preview.sh out.png exact 1 2` (AirPods Max).
