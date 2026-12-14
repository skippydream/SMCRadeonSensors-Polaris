// Copyright © 2023-2024 ChefKiss. Licensed under the Thou Shalt Not Profit License version 1.5.
// See LICENSE for details.

#include "SMCRSCard.hpp"
#include <Headers/kern_iokit.hpp>

OSDefineMetaClassAndStructors(SMCRSCard, OSObject);

bool SMCRSCard::isPolaris(UInt16 deviceID)
{
    return (deviceID >= 0x67C0 && deviceID <= 0x67FF)     // Polaris 10, Polaris 11
           || (deviceID >= 0x6980 && deviceID <= 0x699F);    // Polaris 12
}

bool SMCRSCard::initialise(IOPCIDevice* device)
{
    const auto deviceID = static_cast<UInt16>(WIOKit::readPCIConfigValue(device, WIOKit::kIOPCIConfigDeviceID));
    if (!isPolaris(deviceID)) {
        SYSLOG("RSCard", "Unsupported card 0x%04X", deviceID);
        return false;
    }

    this->dev = device;
    DBGLOG("RSCard", "Polaris card 0x%04X", deviceID);
    return true;
}

// Apple's AMDRadeonX4000 drives the Polaris SMC_IND_INDEX_11/DATA_11 pair and SMU mailbox without a lock
// we can share, so any MMIO from here can corrupt its SMU traffic (seen as a wake hang in
// AMDPM4HWChannel::infiniteWaitOnPowerUp). Its accelerator already publishes these values in
// PerformanceStatistics, so read them from the registry and never touch the GPU registers.
// shortcut: walks the registry on every key read; cache the accelerator if this shows up in profiles.
bool SMCRSCard::copyAppleStatistic(const char* key, UInt32* value)
{
    auto* iter = IORegistryIterator::iterateOver(this->dev, gIOServicePlane, kIORegistryIterateRecursively);
    if (iter == nullptr) { return false; }

    bool found = false;
    while (auto* entry = iter->getNextObject()) {
        if (entry->metaCast("IOAccelerator") == nullptr) { continue; }
        auto* obj   = entry->copyProperty("PerformanceStatistics");
        auto* stats = OSDynamicCast(OSDictionary, obj);
        auto* num   = stats != nullptr ? OSDynamicCast(OSNumber, stats->getObject(key)) : nullptr;
        if (num != nullptr) {
            *value = num->unsigned32BitValue();
            found  = true;
        }
        OSSafeReleaseNULL(obj);
        break;
    }
    iter->release();
    return found;
}

IOReturn SMCRSCard::getTemperature(UInt16* data)
{
    UInt32 value = 0;
    if (!this->copyAppleStatistic("Temperature(C)", &value)) { return kIOReturnNotReady; }
    *data = static_cast<UInt16>(value);
    return kIOReturnSuccess;
}

IOReturn SMCRSCard::getPower(float* data)
{
    UInt32 value = 0;
    if (!this->copyAppleStatistic("Total Power(W)", &value)) { return kIOReturnNotReady; }
    *data = static_cast<float>(value);
    return kIOReturnSuccess;
}
