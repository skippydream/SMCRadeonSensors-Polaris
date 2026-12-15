// Copyright © 2023-2024 ChefKiss. Licensed under the Thou Shalt Not Profit License version 1.5.
// See LICENSE for details.

#include "SMCRadeonSensors.hpp"
#include "KeyImplementations.hpp"
#include "SMCRSCard.hpp"
#include <Headers/kern_api.hpp>
#include <Headers/kern_devinfo.hpp>
#include <Headers/kern_iokit.hpp>
#include <Headers/kern_version.hpp>

bool     ADDPR(debugEnabled)    = true;
uint32_t ADDPR(debugPrintDelay) = 0;

OSDefineMetaClassAndStructors(PRODUCT_NAME, IOService);

IOService* PRODUCT_NAME::probe(IOService* provider, SInt32* score)
{
    if (IOService::probe(provider, score) != this) { return nullptr; }

    this->setProperty("VersionInfo", kextVersion);

    auto* dict = IOService::serviceMatching("IOPCIDevice");
    if (dict == nullptr) {
        SYSLOG("SMCRS", "Failed to create matching dict for IOPCIDevice");
        return nullptr;
    }
    auto* iter = IOService::getMatchingServices(dict);
    dict->release();
    if (iter == nullptr) {
        SYSLOG("SMCRS", "Failed to get iterator over IOPCIDevice");
        return nullptr;
    }
    this->cards = OSArray::withCapacity(0);
    if (this->cards == nullptr) {
        SYSLOG("SMCRS", "Failed to allocate cards array");
        iter->release();
        return nullptr;
    }
    for (auto* device = OSDynamicCast(IOPCIDevice, iter->getNextObject()); device;
         device       = OSDynamicCast(IOPCIDevice, iter->getNextObject()))
    {
        WIOKit::awaitPublishing(device);
        auto vendorID  = WIOKit::readPCIConfigValue(device, WIOKit::kIOPCIConfigVendorID);
        auto classCode = (WIOKit::readPCIConfigValue(device, WIOKit::kIOPCIConfigClassCode) >> 8)
                         & WIOKit::ClassCode::PCISubclassMask;
        if (vendorID == WIOKit::VendorID::ATIAMD
            && (classCode == WIOKit::ClassCode::DisplayController || classCode == WIOKit::ClassCode::VGAController
                || classCode == WIOKit::ClassCode::Ex3DController || classCode == WIOKit::ClassCode::XGAController))
        {
            auto* card = new SMCRSCard{};
            if (card == nullptr) { continue; }
            if (card->initialise(device)) { this->cards->setObject(card); }
            card->release();
        }
    }
    iter->release();

    if (this->cards->getCount() == 0) {
        OSSafeReleaseNULL(this->cards);
        return nullptr;
    }

    DBGLOG("SMCRS", "Found %u cards", this->cards->getCount());

    for (UInt32 i = 0; i < this->cards->getCount(); i++) {
        if (this->getCard(i) == nullptr) { continue; }

        VirtualSMCAPI::addKey(KeyTGxD(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp78, new RGPUTempValue(this, i)));
        VirtualSMCAPI::addKey(KeyTGxP(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp78, new RGPUTempValue(this, i)));
        VirtualSMCAPI::addKey(KeyTGxd(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp78, new RGPUTempValue(this, i)));
        VirtualSMCAPI::addKey(KeyTGxp(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp78, new RGPUTempValue(this, i)));

        VirtualSMCAPI::addKey(KeyPGxR(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp96, new RGPUPowerValue(this, i)));
        VirtualSMCAPI::addKey(KeyPGxC(i), vsmcPlugin.data,
                              VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp96, new RGPUPowerValue(this, i)));

        if (i == 0) {
            VirtualSMCAPI::addKey(KeyTGDD, vsmcPlugin.data,
                                  VirtualSMCAPI::valueWithSp(0, SmcKeyTypeSp78, new RGPUTempValue(this, i)));
        }
    }

    qsort(const_cast<VirtualSMCKeyValue*>(vsmcPlugin.data.data()), vsmcPlugin.data.size(), sizeof(VirtualSMCKeyValue),
          VirtualSMCKeyValue::compare);

    return this;
}

bool PRODUCT_NAME::start(IOService* provider)
{
    if (!IOService::start(provider)) {
        SYSLOG("SMCRS", "Failed to start the parent");
        return false;
    }

    SYSLOG("SMCRS", "Copyright 2023-2024 ChefKiss. If you've paid for this, you've been scammed.");

    this->setProperty("VersionInfo", kextVersion);

    this->workLoop     = IOWorkLoop::workLoop();
    this->refreshTimer = IOTimerEventSource::timerEventSource(this, [](OSObject* owner, IOTimerEventSource*) {
        static_cast<PRODUCT_NAME*>(owner)->refreshCards();
    });
    if (this->workLoop == nullptr || this->refreshTimer == nullptr
        || this->workLoop->addEventSource(this->refreshTimer) != kIOReturnSuccess)
    {
        SYSLOG("SMCRS", "Failed to set up the refresh timer");
        OSSafeReleaseNULL(this->refreshTimer);
        OSSafeReleaseNULL(this->workLoop);
        IOService::stop(provider);
        return false;
    }
    this->refreshTimer->setTimeoutMS(0);

    this->vsmcNotifier = VirtualSMCAPI::registerHandler(vsmcNotificationHandler, this);
    if (this->vsmcNotifier == nullptr) {
        SYSLOG("init", "VirtualSMCAPI::registerHandler failed");
        IOService::stop(provider);
        return false;
    }

    return true;
}

bool PRODUCT_NAME::vsmcNotificationHandler(void* target, void*, IOService* newService, IONotifier*)
{
    if (target == nullptr || newService == nullptr) {
        SYSLOG("SMCRS", "Null notification");
        return false;
    }

    auto& plugin = static_cast<PRODUCT_NAME*>(target)->vsmcPlugin;
    auto  ret = newService->callPlatformFunction(VirtualSMCAPI::SubmitPlugin, true, target, &plugin, nullptr, nullptr);
    if (ret == kIOReturnSuccess) {
        DBGLOG("SMCRS", "Submitted plugin");
        return true;
    }
    if (ret == kIOReturnUnsupported) { SYSLOG("SMCRS", "Plugin submitted to non-VSMC"); }
    else {
        SYSLOG("SMCRS", "Plugin submission failure: 0x%X", ret);
    }
    return false;
}

void PRODUCT_NAME::refreshCards()
{
    this->setProperty("RefreshCount", ++this->refreshCount, 32);
    for (UInt32 i = 0; i < this->getCardCount(); i++) {
        auto* card = this->getCard(i);
        if (card == nullptr) { continue; }
        card->refresh();
        if (i == 0) {
            this->setProperty("GPU0 Status", card->getStatus(), 32);
            this->setProperty("GPU0 Temperature", this->getTemperature(0), 32);
            this->setProperty("GPU0 Power", static_cast<UInt32>(this->getPower(0)), 32);
        }
    }
    this->refreshTimer->setTimeoutMS(RefreshIntervalMs);
}

void PRODUCT_NAME::stop(IOService*) { PANIC("SMCRS", "Called stop!!!"); }

void PRODUCT_NAME::free()
{
    if (this->refreshTimer != nullptr) {
        this->refreshTimer->cancelTimeout();
        if (this->workLoop != nullptr) { this->workLoop->removeEventSource(this->refreshTimer); }
    }
    OSSafeReleaseNULL(this->refreshTimer);
    OSSafeReleaseNULL(this->workLoop);
    OSSafeReleaseNULL(this->cards);
    IOService::free();
}

UInt32 PRODUCT_NAME::getCardCount() { return this->cards ? this->cards->getCount() : 0; }

SMCRSCard* PRODUCT_NAME::getCard(UInt32 index)
{
    if (index >= this->getCardCount()) { return nullptr; }
    return OSDynamicCast(SMCRSCard, this->cards->getObject(index));
}

UInt16 PRODUCT_NAME::getTemperature(UInt32 index)
{
    UInt16 temp = 0;
    auto*  obj  = this->getCard(index);
    if (obj != nullptr) { obj->getTemperature(&temp); }
    return temp;
}

float PRODUCT_NAME::getPower(UInt32 index)
{
    float power = 0.0;
    auto* obj   = this->getCard(index);
    if (obj != nullptr) { obj->getPower(&power); }
    return power;
}

EXPORT extern "C" kern_return_t ADDPR(kern_start)(kmod_info_t*, void*)
{
    lilu_get_boot_args("liludelay", &ADDPR(debugPrintDelay), sizeof(ADDPR(debugPrintDelay)));
    ADDPR(debugEnabled) = checkKernelArgument("-RSDebug") || checkKernelArgument("-liludbgall");
    return KERN_SUCCESS;
}

EXPORT extern "C" kern_return_t ADDPR(kern_stop)(kmod_info_t*, void*) { return KERN_FAILURE; }
