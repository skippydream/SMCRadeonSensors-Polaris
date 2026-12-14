# Upstream and Source Provenance

## Baseline

- Upstream: [ChefKissInc/SMCRadeonSensors](https://github.com/ChefKissInc/SMCRadeonSensors), commit `4bd3195f70d1510d6cdc26f7cead8ed860ba9b99` (17 commits after tag `2.4.0`).
- Intermediate derivative: [kgp-macPro/SMCRadeonSensors-RadeonVII](https://github.com/kgp-macPro/SMCRadeonSensors-RadeonVII) up to `2.5.2` (commit `f0fb45808a4bda2474f7300f5e11db5da1afa825`).

The full Git history of both is preserved in this repository.

## Changes from upstream

- `KeyImplementations.*` and `SMCRadeonSensors.*` are the upstream baseline, adapted to always export the power keys and to report 0 instead of 255 °C while no value is available.
- `SMCRSCard.*` is rewritten: it accepts only Polaris PCI device IDs and reads `Temperature(C)` and `Total Power(W)` from the `PerformanceStatistics` of Apple's accelerator under the card, instead of the upstream MMIO, SMC indirect and SMU mailbox code.
- `AMDCommon.hpp` (register definitions) and all Radeon VII/Vega20 sources from the intermediate derivative are removed.
- The Xcode project is the upstream baseline without `AMDCommon.hpp`, versioned `2.5.3b1`.

## Pinned dependencies

Submodules as in upstream: Lilu, MacKernelSDK, VirtualSMC.

## Attribution

Upstream copyright and source-file license notices remain intact, and `LICENSE` is preserved verbatim.
