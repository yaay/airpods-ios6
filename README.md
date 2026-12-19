# AirPods for iOS 6

The AirPods experience from modern iOS, brought back to jailbroken iPhones and iPads still running iOS 6.

> **Unofficial.** This is a community tweak. It isn't made by Apple and has nothing to do with them.

<p>
<img src="docs/card.png" width="430" alt="The connection card: left bud 93%, right bud 95%, case charging at 64%">
<img src="docs/settings-iphone5-simulated.png" width="200" alt="The AirPods page in Settings on an iPhone 5 sized screen">
</p>

<sub>These pictures are rendered on a Mac from the tweak's own drawing code, and the Settings one is a simulation of an iPhone 5 screen. They aren't device screenshots. If you run this and can take real ones, I'd love to swap them in.</sub>

## What is this?

On a current iPhone, AirPods feel like part of the system. Open the case and a card slides up with the buds and their battery. Noise control is one tap away in Settings. A long press on the stem switches modes.

On iOS 6 none of that exists. AirPods pair like any other Bluetooth headset, and that's where it ends.

I keep an iPad 4 on iOS 6.1.3 and wanted that modern experience on it, so this tweak brings it over, redrawn to look like it shipped with iOS 6.

## What you get

The same things you'd reach for on a new iPhone:

- **The connection card.** It slides up when your AirPods connect, shows the buds and case, and goes away by itself after 6, 10 or 13 seconds. Tap anywhere to close it sooner, or turn it off completely.
- **Battery for each bud and the case.** Exact percentages while the AirPods are connected, like on modern iOS. Before that, or if the connection is slow, you get estimates in 10% steps, marked with ≈.
- **Noise control in Settings.** An AirPods page where you switch between Transparency, Adaptive and Noise Cancellation, right on the device.
- **Press and Hold.** Pick which two or three modes a long press on the stem cycles through, the way the modern AirPods settings let you.
- **An AirPods icon in the status bar.** Optional, and off until you switch it on under Settings → AirPods → Connection Card. It replaces the generic headset battery icon while your AirPods are connected. New in beta 2 and the least tested part.
- **The right picture for your model.** AirPods Pro, regular AirPods and AirPods Max each get their own drawing. The Max shows a single battery, since that's all it has.

It doesn't cover everything modern iOS does. There's no one-tap pairing, ear tip fit test, firmware updates, spatial audio or anything involving iCloud. Pair your AirPods in Settings → Bluetooth the normal way first.

## Will it work for me?

Honestly: it works on my setup, and everything else is waiting for someone to try it.

You need **iOS 6.1.3 (build 10B329)** and a jailbreak. Other iOS 6 versions won't install.

| Device | Status |
| --- | --- |
| iPad 4 Wi-Fi (iPad3,4) | ✅ Tested, this is what I use |
| iPad 4 cellular (iPad3,5, iPad3,6) | 🧪 Untested |
| iPhone 5 (iPhone5,1, iPhone5,2) | 🧪 Untested |
| iPad 3, iPad mini 1 | 🧪 Untested |
| iPhone 4S, iPod touch 5 | 🧪 Untested |

A bit of background on why I'm fairly hopeful about the untested ones. The risky part of this tweak lives inside the system's Bluetooth service, and it only works with an exact copy of that service's program file. Across all of these devices there are only two versions of that file on 6.1.3. iPhone 5 has the same one as my iPad, byte for byte. The older A5 devices share a second one, and I found the right spots in it by comparing its code with mine. That's good evidence, but it's not the same as running it.

The installer checks that file's fingerprint before touching anything. If yours doesn't match, it stops and leaves your device exactly as it was.

iPhone 5 on iOS 6.1.4 isn't supported yet.

It's tested with AirPods Pro 2 (USB-C), the pair I own. Other AirPods Pro, regular AirPods and AirPods Max are recognised too, using model codes published by the [LibrePods](https://github.com/librepods-org/librepods) and [CAPod](https://github.com/d4rken-org/capod) projects, but nobody has tried them yet. Regular AirPods get battery only, since they have no noise control.

## Installing

Add the source in Cydia:

1. Open Cydia and go to **Sources → Edit → Add**.
2. Type `http://yaay.yco.workers.dev/` and tap **Add Source**.
3. Close Settings and stop any music, then find **AirPods for iOS 6** in that source and install it. Bluetooth restarts during the install.
4. Respring and reconnect your AirPods. You'll find **AirPods** in the tweaks section of Settings.

Yes, that's `http`, not `https`. iOS 6 doesn't trust the certificates that today's hosts use, so a secure address simply won't load in Cydia. The downside is that nothing protects the download on the way to you. If you'd like to be sure, compare the package (0.1.0~beta2) with this SHA-256 before installing:

```
38cd0b72a53d23cbfaff2ba1ca6eda07606efc316add440ed059b7547e834d10
```

You'll need MobileSubstrate, PreferenceLoader 2.2.6 or newer, coreutils and OpenSSL. Cydia installs them for you.

This is a beta that runs inside the Bluetooth service, so keep a way to remove it if Bluetooth or the home screen misbehaves (Safe Mode, or SSH over USB). One known weakness: another tweak or unsandboxed app already on your device could read the Bluetooth traffic this tweak listens to, which can include pairing keys.

### Removing it

Cydia → Installed → AirPods for iOS 6 → Modify → Remove, then respring.

If Cydia won't open, boot into Safe Mode or connect over SSH and run:

```sh
dpkg -r io.github.yaay.airpods-ios6
```

Then reboot. Removing the tweak keeps your preferences, and your AirPods keep whatever Press and Hold modes you last set.

## Want to help?

The most useful thing you can do is try it on a device or AirPods model I don't have, and tell me what happened. Even "it refused to install" helps.

[docs/TESTING.md](docs/TESTING.md) lists what to check. Real screenshots are very welcome too. Please hide your name, Bluetooth addresses and serial numbers before you post anything, and don't share packet captures.

## Building it yourself

You need a Mac with Xcode, the iOS SDK and Python 3.10 or newer. No Theos.

```sh
sh build.sh
```

That compiles the three parts for iOS 6, runs the tests, renders the preview images and builds the package into `dist/repo/debs/`. It never touches a device.

## How it works

There are three small parts:

- **The card** lives in SpringBoard. It notices when AirPods connect and draws the popup. Everything on it is drawn in code with Core Graphics, so there are no image files.
- **The Bluetooth add-on** lives in the Bluetooth service. It turns on the system's own packet log to hear the battery broadcasts AirPods send out, and it opens the same control channel Apple's devices use for exact battery and mode changes.
- **The Settings page** is a regular PreferenceLoader bundle.

The protocol knowledge comes from people who worked it out before me: [LibrePods](https://github.com/librepods-org/librepods/blob/main/docs/AAP%20Definitions.md), [airpods-ctl](https://github.com/BorgoGustavo/airpods-ctl/blob/master/docs/aap-protocol-notes.md), [Calvados](https://github.com/kronerm/calvados/blob/main/crates/protocol/src/protocol.rs) and [CAPod](https://github.com/d4rken-org/capod). Thank you. I used their documentation and model lists, not their code.

## A note on AI

I built this with a lot of help from an AI coding assistant, and tested it by hand on my iPad. I'm saying so because you're about to let it run inside your Bluetooth service and you deserve to know how it was made.

## License

[MIT](LICENSE), covering the code and the drawings. No Apple artwork or code is included.

The status bar icon uses two shapes from [Tabler Icons](https://github.com/tabler/tabler-icons), also MIT. See [docs/THIRD-PARTY.md](docs/THIRD-PARTY.md).

AirPods, AirPods Pro, AirPods Max, iPad, iPhone and iPod touch are trademarks of Apple Inc.
