// Copyright © 2023-2024 ChefKiss. Licensed under the Thou Shalt Not Profit License version 1.5.
// See LICENSE for details.

#include "SMCRSCard.hpp"
#include <Headers/kern_iokit.hpp>
#include <libkern/c++/OSSerialize.h>
#include <libkern/c++/OSUnserialize.h>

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
bool SMCRSCard::copyAppleStatistic(const char* key, UInt32* value)
{
    auto* iter = IORegistryIterator::iterateOver(this->dev, gIOServicePlane, kIORegistryIterateRecursively);
    if (iter == nullptr) { return false; }

    bool found   = false;
    this->status = 1;    // 1: no IOAccelerator below the PCI device
    while (auto* entry = iter->getNextObject()) {
        if (entry->metaCast("IOAccelerator") == nullptr) { continue; }
        auto* obj   = entry->copyProperty("PerformanceStatistics");
        auto* stats = OSDynamicCast(OSDictionary, obj);
        bool  had   = obj != nullptr;
        // The accelerator stores its own statistics object that only becomes a dictionary when serialized,
        // which is what ioreg sees; do the same round trip here.
        if (stats == nullptr && obj != nullptr) {
            auto* ser = OSSerialize::withCapacity(4096);
            if (ser != nullptr && obj->serialize(ser)) {
                OSSafeReleaseNULL(obj);
                obj   = OSUnserializeXML(ser->text());
                stats = OSDynamicCast(OSDictionary, obj);
            }
            OSSafeReleaseNULL(ser);
        }
        auto* num    = stats != nullptr ? OSDynamicCast(OSNumber, stats->getObject(key)) : nullptr;
        // 2: no property, 5: property not convertible to a dictionary, 3: no key, 4: ok
        this->status = !had ? 2 : stats == nullptr ? 5 : num == nullptr ? 3 : 4;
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

// Called from the refresh timer only: VirtualSMC runs readAccess inside its MMIO trap handler, where walking
// the registry (allocations, registry lock) is not allowed, so key reads only return these cached values.
void SMCRSCard::refresh()
{
    UInt32 value = 0;
    if (this->copyAppleStatistic("Temperature(C)", &value)) { this->temperature = static_cast<UInt16>(value); }
    if (this->copyAppleStatistic("Total Power(W)", &value)) { this->power = static_cast<float>(value); }
}

IOReturn SMCRSCard::getTemperature(UInt16* data)
{
    *data = this->temperature;
    return kIOReturnSuccess;
}

IOReturn SMCRSCard::getPower(float* data)
{
    *data = this->power;
    return kIOReturnSuccess;
}
