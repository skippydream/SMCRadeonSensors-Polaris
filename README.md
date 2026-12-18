# SMCRadeonSensors-Polaris

VirtualSMC plug-in that exports AMD Polaris GPU temperature as SMC keys, without touching the GPU registers.

Supported GPUs: Polaris 10/11/12 (RX 460/470/480, RX 550/560, RX 570/580/590, and their Pro/WX variants), on Intel (`x86_64`) Hackintoshes running a macOS version with Apple's native Polaris driver (AMDRadeonX4000).

## Built with Claude

This project was made with [Claude](https://www.anthropic.com/claude) (Anthropic), used through Claude Code. Claude analyzed the kernel panic and sleep/wake failure reports, researched the cause, chose the approach of reading Apple's `PerformanceStatistics` instead of GPU registers, wrote the code, the scripts and this documentation. I directed the work, reviewed every change, and test it on my own Polaris hardware.

## Why this exists

Upstream [SMCRadeonSensors](https://github.com/ChefKissInc/SMCRadeonSensors) reads Polaris temperature through the SMC indirect register pair `SMC_IND_INDEX_11/DATA_11` and power through the SMU mailbox. Apple's AMDRadeonX4000 driver uses the same registers, and the two drivers share no lock. A sensor read that lands while Apple is talking to the SMU, for example while it reloads the SMU state on wake, can corrupt that traffic. The GPU then never comes back from sleep, hanging in `AMDPM4HWChannel::infiniteWaitOnPowerUp`.

Apple's accelerator already measures the temperature and publishes it in its `PerformanceStatistics` registry property (`Temperature(C)`). This kext reads it from there, so it never accesses the GPU's MMIO BAR or SMU.

### No GPU power

Unlike upstream, this kext does not export GPU power (`PG0R`, `PG0C`). Upstream reads it from the SMU, which is the access that causes the wake hang. Apple's `PerformanceStatistics` also has a `Total Power(W)` value, but on Polaris it does not follow real board power: on an RX 580 it stays around 120 W at idle, with 0 % activity and fans stopped, and does not drop when the memory clock falls from 2100 to 300 MHz. Rather than export a wrong value, the power keys are left out.

This fix is meant for macOS Tahoe (26), where the wake hang was observed. On macOS Sequoia (15) and earlier the problem has not been observed, so upstream SMCRadeonSensors should be fine there and this kext is not needed.

## SMC keys

| Key | Value | Source |
| --- | --- | --- |
| `TG0D`, `TG0P`, `TG0d`, `TG0p`, `TGDD` | GPU temperature (°C, `sp78`) | `PerformanceStatistics` → `Temperature(C)` |

Additional Polaris cards use indexes `1`–`F` (`TG1D`, …). `TGDD` refers to the first card.

Values refresh once per second. Until Apple's accelerator has published its statistics (early boot), the keys read 0.

To diagnose, `ioreg -w0 -c SMCRadeonSensors -r -d1` shows `RefreshCount`, `GPU0 Temperature` and `GPU0 Status` (4 = ok; 1 = no accelerator, 2 = no statistics, 3 = key missing, 5 = statistics not readable).

## Requirements

- [Lilu](https://github.com/acidanthera/Lilu) 1.2.0 or newer
- [VirtualSMC](https://github.com/acidanthera/VirtualSMC) 1.0.0 or newer
- A Polaris GPU running on Apple's native AMD driver

## Installation

1. Back up your working EFI.
2. Put `SMCRadeonSensors.kext` in `EFI/OC/Kexts` and add it to `config.plist` after Lilu and VirtualSMC. It replaces upstream `SMCRadeonSensors.kext`: keep a single `org.ChefKiss.SMCRadeonSensors` entry.
3. Reboot and check the loaded version:

```sh
kmutil showloaded --list-only | grep -i radeonsensors
```

Apps that read SMC keys, such as [Stats](https://github.com/exelban/stats) (Sensors → "GPU AMD Radeon"), show the temperature.

## Building

```sh
git clone --recursive https://github.com/skippydream/SMCRadeonSensors-Polaris.git
cd SMCRadeonSensors-Polaris
./Scripts/build-release.sh
```

The product is `SMCRadeonSensors.kext`, bundle identifier `org.ChefKiss.SMCRadeonSensors`, architecture `x86_64`.

## Status

2.5.3 is stable. Temperature readings and sleep/wake, including sleeps of several hours and daily use since the 2.5.3b1 beta, are validated on one Polaris 10 card (RX 580, macOS 26.7.2). Polaris 11/12 cards are untested. See the [change log](Changelog.md).

## Credits

- **[ChefKissInc](https://github.com/ChefKissInc) / [SMCRadeonSensors](https://github.com/ChefKissInc/SMCRadeonSensors)**: the original project, whose code, copyright notices and license this project keeps.
- **[KGP / kgp-macPro](https://github.com/kgp-macPro) / [SMCRadeonSensors-RadeonVII](https://github.com/kgp-macPro/SMCRadeonSensors-RadeonVII)** and **[LorysMay](https://github.com/LorysMay)**: the Radeon VII derivative this project was split from. Its Git history is preserved here.
- **[Acidanthera](https://github.com/acidanthera)**: Lilu, VirtualSMC and MacKernelSDK.
- **[Aluveitie](https://github.com/aluveitie/RadeonSensor)** and **[FakeSMC3 contributors](https://github.com/CloverHackyColor/FakeSMC3_with_plugins)**: earlier Radeon sensor work acknowledged by upstream.
- **Linux AMDGPU contributors**: register and SMU behavior references.
- **Claude by [Anthropic](https://github.com/anthropics)**: research, implementation and documentation of this project, under human direction and review (see [Built with Claude](#built-with-claude)).

See [NOTICE](NOTICE) and [Upstream and provenance](Documentation/UPSTREAM.md).

## License

Licensed under the upstream **Thou Shalt Not Profit License version 1.5**, preserved unmodified in [LICENSE](LICENSE).
