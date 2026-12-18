# Change log

## 2.5.3 (18/12/2026, SMCRadeonSensors-Polaris)

First stable release. The temperature path is the same as 2.5.3b1, which has run without problems since its release, including daily sleep/wake cycles.

- Removed the GPU power keys (`PG0R`, `PG0C`) and the `GPU0 Power` registry property. Apple's `Total Power(W)` does not follow real Polaris board power (about 120 W at idle, unchanged when the memory clock drops from 2100 to 300 MHz), so the value was wrong. Upstream reads real power from the SMU, which is the access this kext avoids, so power is no longer available. This is a regression from upstream.

## 2.5.3b1 (15/12/2026, SMCRadeonSensors-Polaris)

### Polaris-only split

- Split from SMCRadeonSensors-RadeonVII as SMCRadeonSensors-Polaris. The kext stays `SMCRadeonSensors.kext` with the same bundle identifier.
- Polaris temperature and power now come from Apple's accelerator `PerformanceStatistics` (`Temperature(C)`, `Total Power(W)`) instead of `SMC_IND_INDEX_11`/SMU mailbox MMIO, which Apple's AMDRadeonX4000 uses concurrently. This targets the wake hang in `AMDPM4HWChannel::infiniteWaitOnPowerUp`.
- Removed all Radeon VII/Vega20 telemetry (clocks, fan, SMU observer, active power, sleep/wake lifecycle, Lilu HWLibs routing) and support for non-Polaris GPUs.
- Values are refreshed once per second by a timer and cached; key reads only return the cache. VirtualSMC serves key reads from its MMIO trap handler, where walking the registry is not allowed (keys read 127 °C / 0 W before).
- Apple's in-kernel `PerformanceStatistics` is not an `OSDictionary`; it is serialized and parsed back, as `ioreg` sees it.
- Added `RefreshCount`, `GPU0 Status`, `GPU0 Temperature` and `GPU0 Power` registry properties for diagnosis.
- Temperature and power keys validated on a Polaris 10 (Ellesmere) card, along with sleep/wake, including sleeps of several hours.

## Earlier versions (SMCRadeonSensors-RadeonVII)

The entries below describe the Radeon VII derivative this project was split from.

## 2.5.2 (05/12/2026)

### Golden Gate and shared identity fix

- Enabled the optional Vega20 SMU observer and Active Power path on Darwin 27 when the loaded Apple HWLibs symbols and instruction patterns pass the existing runtime checks.
- Fixed a startup-order race also present in the Tahoe path: early Lilu PCI identification could still be pending when the later VirtualSMC card registered, causing a false physical-identity mismatch and disabling `PG0R` for that boot.
- Deferred the identity decision until both results are ready. Periodic power transactions now require a verified vendor, device, and registry-entry match; a genuine mismatch still fails closed.
- Kept the same four opt-in telemetry boot arguments on Tahoe and Golden Gate.
- Physically validated the source-equivalent 2.5.1 candidate's `PG0R` and existing frequency, temperature, and zero-RPM fan readings on Radeon VII / Intel X299 under Golden Gate `26B131`. The packaged 2.5.2 binary still needs a hardware regression test.

## 2.5.1 (11/08/2026)

### Sleep/Wake Reliability

- Added a coordinated Vega20 MP1 telemetry sleep/wake lifecycle.
- Added post-wake GFXCLK/UCLK recovery for `CG0C`/`CG0M`.
- Added post-wake Radeon VII fan-RPM recovery for `F7Ac`.
- Added safe suspend/rearm handling for periodic `PG0R` Power telemetry.
- Reacquires a fresh Apple reserved-VRAM/native-MC Power destination when Apple's Vega20 initialization creates a new allocator epoch.
- Hardware-validated across three consecutive Radeon VII sleep/wake cycles.
- Preserved the existing SMC key semantics and telemetry algorithms.

## 2.5.0 (10/08/2026)

### Enhancements

- Added hardware-validated Radeon VII/Vega20 `CG0C` GFXCLK and `CG0M` UCLK telemetry.
- Added read-only `F7Ac`/`F7ID` fan telemetry with valid zero-RPM handling and `FNum` integration.
- Added the pass-through Vega20 SMU traffic observer used by Active Power.
- Added periodic `PG0R` Power from Apple's 92-byte Vega20 Table 6 using Apple's reserved-VRAM allocator and the allocator-provided native AMD MC address.
- Preserved four explicit experimental opt-in boot arguments for telemetry activation.
- Fixed the Lilu plugin bootstrap required for reliable `AMDRadeonX5000HWLibs` target routing.

### Validation

- Hardware-validated on AMD Radeon VII under macOS Tahoe builds `25F71`, `25G72`, and `25G76`.

### Publication

- Established the independent SMCRadeonSensors-RadeonVII publication on exact upstream commit `4bd3195f70d1510d6cdc26f7cead8ed860ba9b99`.
- Preserved upstream Git ancestry, license, dependencies, and attribution.
- Removed abandoned passive PMLog and one-shot helper research material from the publication product.

## 2.4.0 (14/11/2025)

### Enhancements

- Cleaned up code and logic.
- Changed debug arg to `-RSDebug`.
- Add power readings for SI, CI, VI, AI.

### Bug Fixes

- Ensure PCI memory space is enabled.
- Call IOService::stop when registerHandler fails.
- Device ID 0x730F is Fiji, not 0x7301.
- Sleep after checking PM_STATUS_95.
- Misc fixes.

**NOTE:** RadeonGadget has been removed. The project is now a single VirtualSMC plug-in. Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in. The philosophy behind this is to have as close to native experience as possible. Replacements for RadeonGadget include, but are not limited to, XS-Labs' Hot, exelban's Stats, iStat Menus (paid) and similar.

## 2.3.1 (27/10/2024)

### Enhancements

- Bumped submodules and improved optimisation settings

**NOTE:** RadeonGadget has been removed. The project is now a single VirtualSMC plug-in. Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in. The philosophy behind this is to have as close to native experience as possible. Replacements for RadeonGadget include, but are not limited to, XS-Labs' Hot, exelban's Stats, iStat Menus (paid) and similar.

## 2.3.0 (30/09/2024)

### Enhancements

- General project fixes and clean-up.

**NOTE:** RadeonGadget has been removed. The project is now a single VirtualSMC plug-in. Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in. The philosophy behind this is to have as close to native experience as possible. Replacements for RadeonGadget include, but are not limited to, XS-Labs' Hot, exelban's Stats, iStat Menus (paid) and similar.

## 2.2.0 (25/05/2024)

### Bug fixes

- On some systems cards would fail to register due to the register MMIO failing to be mapped early.

**NOTE**: RadeonGadget has been removed. The project is now a single VirtualSMC plug-in. Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in. The philosophy behind this is to have as close to native experience as possible. Replacements for RadeonGadget include, but are not limited to, XS-Labs' Hot, exelban's Stats, iStat Menus (paid) and similar.

## 2.1.0 (25/05/2024)

### Bug fixes

- Incorrect temperature readings were reported on Polaris and older cards.

**NOTE:** RadeonGadget has been removed. The project is now a single VirtualSMC plug-in. Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in. The philosophy behind this is to have as close to native experience as possible. Replacements for RadeonGadget include, but are not limited to, XS-Labs' Hot, exelban's Stats, iStat Menus (paid) and similar.

## 2.0.0 (20/04/2024)

### Enhancements

- RadeonGadget has been removed; the project is now a single VirtualSMC plug-in.

  Don't forget to remove the old SMCRadeonGPU/RadeonSensor combination before putting this in.

  The philosophy behind this is to have as close to native experience as possible.

  Recommended apps for viewing sensors on the system: XS-Labs' Hot, exelban's Stats, iStat Menus (paid), etc.

  Not affiliated with any of these people, just mentioning them for your convenience.

## 1.3.0 (15/09/2023)

### Bug fixes

- Vega20-based dGPUs failed to read temperature.

### Enhancements

- Add Vega12-based GPU support.
- Simplify RMMIO and IOPCIDevice filter logic.

## 1.2.0 (13/09/2023)

### Bug fixes

- Code architecture bug caused SMCRadeonGPU to have no readings.

### Enhancements

- Implement TGDD SMC key.

## 1.1.0 (08/07/2023)

### Bug fixes

- Temperature readings on Navi were broken
- RSensorCard would sometimes fail because RMMIO was mapped too early

## 1.0.0 (24/06/2023)

### Enhancements

- Major code rewrite
- Improve temperature reading logic
- Add AMD iGPU support
- Improve gadget app pop-over design
