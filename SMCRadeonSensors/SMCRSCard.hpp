// Copyright © 2023-2024 ChefKiss. Licensed under the Thou Shalt Not Profit License version 1.5.
// See LICENSE for details.

#pragma once
#include <IOKit/IOService.h>
#include <IOKit/pci/IOPCIDevice.h>

class SMCRSCard : public OSObject
{
    OSDeclareDefaultStructors(SMCRSCard);

    IOPCIDevice* dev{nullptr};
    UInt16       temperature{0};    // 0 until Apple's accelerator publishes a value
    float        power{0};
    UInt32       status{0};    // last copyAppleStatistic step reached, published in ioreg for diagnosis

    bool copyAppleStatistic(const char* key, UInt32* value);

public:
    static bool isPolaris(UInt16 deviceID);

    bool     initialise(IOPCIDevice* device);
    void     refresh();
    UInt32   getStatus() const { return this->status; }
    IOReturn getTemperature(UInt16* data);
    IOReturn getPower(float* data);
};
