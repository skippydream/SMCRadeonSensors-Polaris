// Copyright © 2023-2024 ChefKiss. Licensed under the Thou Shalt Not Profit License version 1.5.
// See LICENSE for details.

#pragma once
#include <IOKit/IOService.h>
#include <IOKit/pci/IOPCIDevice.h>

class SMCRSCard : public OSObject
{
    OSDeclareDefaultStructors(SMCRSCard);

    IOPCIDevice* dev{nullptr};

    bool copyAppleStatistic(const char* key, UInt32* value);

public:
    static bool isPolaris(UInt16 deviceID);

    bool     initialise(IOPCIDevice* device);
    IOReturn getTemperature(UInt16* data);
    IOReturn getPower(float* data);
};
