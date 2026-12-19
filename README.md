# AirPods for iOS 6

**Unofficial.** A community tweak, not made by or affiliated with Apple.

A connection card, battery display and listening controls for AirPods Pro 2 on a jailbroken iPad running iOS 6.

**Experimental beta · iOS 6.1.3 on iPad 3, iPad 4, iPad mini, iPhone 4S, iPhone 5 and iPod touch 5.** The only tested hardware combination is a Wi-Fi iPad 4 (iPad3,4) on iOS 6.1.3 build 10B329 with AirPods Pro 2 (USB-C). Every other accepted model is untested: the cellular iPad 4 (iPad3,5, iPad3,6), iPad 3 (iPad3,1 to iPad3,3), iPad mini (iPad2,5 to iPad2,7), iPhone 4S (iPhone4,1), iPhone 5 (iPhone5,1, iPhone5,2) and iPod touch 5 (iPod5,1). The installer accepts a device only if its Bluetooth server file is one of the two files listed in `tweak-bt/builds.h`. Otherwise it refuses and changes nothing. iPhone 5 uses the same file as the tested iPad 4. For iPad 3, iPad mini, iPhone 4S and iPod touch 5 the addresses inside their file were found by comparing code with the tested file, and have never run on a device. On iPhone and iPod touch the card and the Settings artwork are the iPad drawings shrunk to fit a 320-point screen, checked only in rendered previews. iPhone 5 on iOS 6.1.4 is not accepted. Development builds ran on that hardware. The public package still needs a clean Cydia install and removal test. The installer checks the model, OS build and Bluetooth server fingerprint.

<img src="docs/card.png" width="470" alt="Connection card showing 93 percent left, 95 percent right and a charging case at 64 percent">

*Preview rendered from the public drawing code with sample readings.*

## What it does

- Shows a dismissible card when the AirPods connect. Choose 6, 10 or 13 seconds, or disable the card.
- Shows individual left, right and case levels. A nearby estimate is marked ≈ or <10%. Exact values are the latest reports received from the connected AirPods. The case can stop reporting when its lid closes.
- Adds **Settings → AirPods Pro** through PreferenceLoader. Choose Transparency, Adaptive or Noise Cancellation.
- Lets you select two or three listening modes for press and hold. Left and Right share one list. To swap one of two modes, add the third before removing another.

<img src="docs/settings.png" width="510" alt="Settings header previews showing connected, partial and disconnected battery states">

The card uses original Core Graphics illustrations with an animated entrance. Pair through Settings → Bluetooth first. There is no iCloud pairing, ear tip test, firmware updater or per-stem assistant assignment.

## Before installing

The Bluetooth extension runs inside BTServer and uses private interfaces specific to this build. A failure could interrupt Bluetooth, and a SpringBoard failure could require Safe Mode. Keep a backup and a working USB recovery method. Do not install on a daily driver. The package refuses to replace another installation of this tweak, an existing Bluetooth capture or a different BTServer binary. Leave these safeguards intact.

A jailbreak with MobileSubstrate, PreferenceLoader 2.2.6 or newer, coreutils and OpenSSL is required. No Mac-side setup, SSH password or pairing key is part of the package. The tweak itself needs no internet connection.

## Installation and removal

The Cydia source is staged for testing. Only use a repository URL once it is announced in a verified release. Legacy TLS compatibility on iOS 6 still needs testing.

1. Close Settings, stop playback and install the matching beta from Cydia. Bluetooth will restart.
2. Respring, reopen Settings and reconnect the buds. The Settings entry appears in the PreferenceLoader section.
3. To uninstall, use Cydia → Installed → AirPods for iOS 6 → Modify → Remove. Respring and reopen Settings. If the interface is unavailable, use Safe Mode or an existing root shell and run `dpkg -r io.github.yaay.airpods-ios6`, then reboot.

Removing the package leaves your local preferences and any modes recorded by the earbuds in place. It never tries to restore an unknown prior cycle.

## Important limitations

- A checkmark means the iPad completed sending a request. The AirPods have not reported their saved cycle in our tests. A stem press or a change on another device can leave the display out of sync.
- A nearby estimate cannot establish ownership. Another nearby pair can interfere. The direct control path requires a matching connected audio peer.
- The case may initially show no value. An exact value is the last report, and its measurement time can be older than its display time.
- Idle power, prolonged playback and coexistence with other Bluetooth tweaks need more testing.

## Building and testing

On a Mac with Xcode, the iPhoneOS SDK, command line tools and Python 3.10+, run `sh build.sh` from the repository root. The scripts target armv7 and generate link stubs for iOS 6. The build checks the controller and protocol code, signs the binaries locally, renders previews and exercises the package scripts in an isolated fixture. It never deploys to a device.

The launchable archive is in `dist/repo/debs/`. The flat APT indexes are in `dist/repo/`. See [packaging and validation](docs/TESTING.md) for the remaining device checks.

## Privacy and credits

The add-on reads a local Bluetooth diagnostic stream through a private FIFO. Packet contents are processed in memory. The public build omits development logging. Battery snapshots and session state use temporary files, and preferences are stored locally. Please omit names, addresses, serials and captures from reports.

Protocol references include [LibrePods](https://github.com/librepods-org/librepods/blob/main/docs/AAP%20Definitions.md), [airpods-ctl](https://github.com/BorgoGustavo/airpods-ctl/blob/master/docs/aap-protocol-notes.md) and [Calvados](https://github.com/kronerm/calvados/blob/main/crates/protocol/src/protocol.rs). This project was developed with substantial AI assistance and hands-on iPad testing. It is independent of Apple. AirPods and iPad are Apple trademarks.

## License

[MIT](LICENSE). This covers the code and the original artwork. No Apple artwork or code is included.
