#ifndef __INTERRUPTS_H
#define __INTERRUPTS_H
#include "types.hpp"
#include "port.hpp"
#include "gdt.hpp"


struct InterruptManager;

struct InterruptHandler
{
    virtual uint32_t HandleInterrupt(uint32_t esp);


    protected:
        uint8_t interruptNumber;
        InterruptManager* interruptManager;

        InterruptHandler(uint8_t interruptNumber, InterruptManager* interruptManager);
        ~InterruptHandler();
};


struct InterruptManager
{
    friend struct InterruptHandler;
    InterruptHandler* handlers[256];

    static uint32_t handleInterrupt(uint8_t interruptNumber, uint32_t esp);
    static void HandleException0x00();
    static void HandleException0x01();
    static void HandleException0x02();
    static void HandleException0x03();
    static void HandleException0x04();
    static void HandleException0x05();
    static void HandleException0x06();
    static void HandleException0x07();
    static void HandleException0x08();
    static void HandleException0x09();
    static void HandleException0x0A();
    static void HandleException0x0B();
    static void HandleException0x0C();
    static void HandleException0x0D();
    static void HandleException0x0E();
    static void HandleException0x0F();
    static void HandleException0x10();
    static void HandleException0x11();
    static void HandleException0x12();
    static void HandleException0x13();
    static void HandleInterruptRequest0x00();
    static void HandleInterruptRequest0x01();
    static void IgnoreInterruptRequest();
    uint32_t DoHandleInterrupt(uint8_t interruptNumber, uint32_t esp);
    void Activate();
    static void Panic(uint8_t exception, uint32_t esp);
    void Deactivate();

    InterruptManager(GlobalDescriptorTable* gdt);
    ~InterruptManager();

    protected:
        static InterruptManager* ActiveInterruptManager;
        struct GateDescriptor
        {
            uint16_t handlerAddressLowBits;
            uint16_t gdt_codeSegmentSelector;
            uint8_t reserved;
            uint8_t access;
            uint16_t handlerAddressHighBits;
        }__attribute__((packed));

        struct InterruptDescriptorTablePointer
        {
            uint16_t size;
            uint32_t base;
        } __attribute__((packed));
    static GateDescriptor interruptDescriptorTable[256];
    static void SetInterruptDescriptorTableEntry(
        uint8_t interruptNumber,
        uint16_t codeSegmentSelectorOffset,
        void (*handler)(),
        uint8_t DescriptorPrivilegeLevel,
        uint8_t DescriptorType
    );


    Port8BitSlow picMasterCommand;
    Port8BitSlow picMasterData;
    Port8BitSlow picSlaveCommand;
    Port8BitSlow picSlaveData;
};


#endif //__INTERRUPTS_H