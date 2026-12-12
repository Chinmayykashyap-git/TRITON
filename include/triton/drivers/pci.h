#ifndef TRITON_DRIVERS_PCI_H
#define TRITON_DRIVERS_PCI_H

#include <triton/common/types.h>
#include <triton/drivers/driver.h>
#include <triton/hal/port.h>
#include <triton/interrupts/interrupts.h>

namespace triton {
namespace drivers {

enum class BaseAddressRegisterType : uint8_t {
    MemoryMapping = 0,
    InputOutput   = 1
};

struct BaseAddressRegister {
    bool prefetchable;
    uint8_t* address;
    uint32_t size;
    BaseAddressRegisterType type;
};

struct PeripheralComponentInterconnectDeviceDescriptor {
    uint32_t port_base;
    uint32_t interrupt;

    uint16_t bus;
    uint16_t device;
    uint16_t function;

    uint16_t vendor_id;
    uint16_t device_id;

    uint8_t class_id;
    uint8_t subclass_id;
    uint8_t interface_id;
    uint8_t revision;
};

class PeripheralComponentInterconnectController {
public:
    PeripheralComponentInterconnectController();
    ~PeripheralComponentInterconnectController();

    uint32_t Read(uint16_t bus, uint16_t device, uint16_t function, uint32_t register_offset);
    void Write(uint16_t bus, uint16_t device, uint16_t function, uint32_t register_offset, uint32_t value);
    bool DeviceHasFunctions(uint16_t bus, uint16_t device);

    void SelectDrivers(DriverManager* driver_manager, interrupts::InterruptManager* interrupts);
    PeripheralComponentInterconnectDeviceDescriptor GetDeviceDescriptor(
        uint16_t bus, uint16_t device, uint16_t function);
    BaseAddressRegister GetBaseAddressRegister(
        uint16_t bus, uint16_t device, uint16_t function, uint16_t bar);
    Driver* GetDriver(PeripheralComponentInterconnectDeviceDescriptor dev,
                      interrupts::InterruptManager* interrupts);

    Driver* GetNetworkDriver() const { return network_driver_; }

private:
    hal::Port32Bit data_port_;
    hal::Port32Bit command_port_;
    Driver* network_driver_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_PCI_H
