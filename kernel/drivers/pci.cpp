#include <triton/drivers/pci.h>
#include <triton/drivers/amd_am79c973.h>
#include <triton/core/console.h>
#include <triton/memory/heap.h>

namespace triton {
namespace drivers {

PeripheralComponentInterconnectController::PeripheralComponentInterconnectController()
    : data_port_(0xCFC),
      command_port_(0xCF8),
      network_driver_(nullptr)
{}

PeripheralComponentInterconnectController::~PeripheralComponentInterconnectController() {}

uint32_t PeripheralComponentInterconnectController::Read(
    uint16_t bus, uint16_t device, uint16_t function, uint32_t register_offset)
{
    uint32_t id =
        (0x1U << 31) |
        ((static_cast<uint32_t>(bus) & 0xFF) << 16) |
        ((static_cast<uint32_t>(device) & 0x1F) << 11) |
        ((static_cast<uint32_t>(function) & 0x07) << 8) |
        (register_offset & 0xFC);

    command_port_.Write(id);
    uint32_t result = data_port_.Read();
    return result >> (8 * (register_offset % 4));
}

void PeripheralComponentInterconnectController::Write(
    uint16_t bus, uint16_t device, uint16_t function, uint32_t register_offset, uint32_t value)
{
    uint32_t id =
        (0x1U << 31) |
        ((static_cast<uint32_t>(bus) & 0xFF) << 16) |
        ((static_cast<uint32_t>(device) & 0x1F) << 11) |
        ((static_cast<uint32_t>(function) & 0x07) << 8) |
        (register_offset & 0xFC);

    command_port_.Write(id);
    data_port_.Write(value);
}

bool PeripheralComponentInterconnectController::DeviceHasFunctions(uint16_t bus, uint16_t device) {
    return (Read(bus, device, 0, 0x0E) & (1 << 7)) != 0;
}

PeripheralComponentInterconnectDeviceDescriptor
PeripheralComponentInterconnectController::GetDeviceDescriptor(
    uint16_t bus, uint16_t device, uint16_t function)
{
    PeripheralComponentInterconnectDeviceDescriptor desc;
    desc.bus = bus;
    desc.device = device;
    desc.function = function;

    desc.vendor_id    = static_cast<uint16_t>(Read(bus, device, function, 0x00));
    desc.device_id    = static_cast<uint16_t>(Read(bus, device, function, 0x02));
    desc.class_id     = static_cast<uint8_t>(Read(bus, device, function, 0x0B));
    desc.subclass_id  = static_cast<uint8_t>(Read(bus, device, function, 0x0A));
    desc.interface_id = static_cast<uint8_t>(Read(bus, device, function, 0x09));
    desc.revision     = static_cast<uint8_t>(Read(bus, device, function, 0x08));
    desc.interrupt    = static_cast<uint8_t>(Read(bus, device, function, 0x3C));
    desc.port_base    = 0;
    return desc;
}

BaseAddressRegister PeripheralComponentInterconnectController::GetBaseAddressRegister(
    uint16_t bus, uint16_t device, uint16_t function, uint16_t bar)
{
    BaseAddressRegister result;
    result.prefetchable = false;
    result.address = nullptr;
    result.size = 0;
    result.type = BaseAddressRegisterType::MemoryMapping;

    uint32_t header_type = Read(bus, device, function, 0x0E) & 0x7F;
    uint16_t max_bars = static_cast<uint16_t>(6 - (4 * header_type));
    if (bar >= max_bars) {
        return result;
    }

    uint32_t bar_value = Read(bus, device, function, 0x10 + 4 * bar);
    result.type = (bar_value & 0x1) ? BaseAddressRegisterType::InputOutput
                                    : BaseAddressRegisterType::MemoryMapping;

    if (result.type == BaseAddressRegisterType::MemoryMapping) {
        result.prefetchable = ((bar_value >> 3) & 0x1) != 0;
        result.address = reinterpret_cast<uint8_t*>(bar_value & ~0xFU);
    } else {
        result.address = reinterpret_cast<uint8_t*>(bar_value & ~0x3U);
        result.prefetchable = false;
    }

    return result;
}

Driver* PeripheralComponentInterconnectController::GetDriver(
    PeripheralComponentInterconnectDeviceDescriptor dev,
    interrupts::InterruptManager* interrupts)
{
    switch (dev.vendor_id) {
        case 0x1022: // AMD
            switch (dev.device_id) {
                case 0x2000: { // Am79C973 (PCnet-FAST III)
                    core::kprint("[PCI] Bound AMD Am79C973 Ethernet NIC\n");
                    Driver* nic = new AmdAm79c973(&dev, interrupts);
                    network_driver_ = nic;
                    return nic;
                }
                default:
                    break;
            }
            break;
        default:
            break;
    }
    return nullptr;
}

void PeripheralComponentInterconnectController::SelectDrivers(
    DriverManager* driver_manager,
    interrupts::InterruptManager* interrupts)
{
    for (uint16_t bus = 0; bus < 8; ++bus) {
        for (uint16_t device = 0; device < 32; ++device) {
            uint16_t num_functions = DeviceHasFunctions(bus, device) ? 8 : 1;
            for (uint16_t function = 0; function < num_functions; ++function) {
                PeripheralComponentInterconnectDeviceDescriptor dev =
                    GetDeviceDescriptor(bus, device, function);

                if (dev.vendor_id == 0x0000 || dev.vendor_id == 0xFFFF) {
                    continue;
                }

                for (uint16_t bar_num = 0; bar_num < 6; ++bar_num) {
                    BaseAddressRegister bar =
                        GetBaseAddressRegister(bus, device, function, bar_num);
                    if (bar.address && bar.type == BaseAddressRegisterType::InputOutput) {
                        dev.port_base = reinterpret_cast<uint32_t>(bar.address);
                    }
                }

                core::kprint("[PCI] Bus ");
                core::kprint_hex8(static_cast<uint8_t>(bus));
                core::kprint(" Dev ");
                core::kprint_hex8(static_cast<uint8_t>(device));
                core::kprint(" Fn ");
                core::kprint_hex8(static_cast<uint8_t>(function));
                core::kprint(" -> VID=");
                core::kprint_hex(dev.vendor_id);
                core::kprint(" DID=");
                core::kprint_hex(dev.device_id);
                core::kprint("\n");

                Driver* driver = GetDriver(dev, interrupts);
                if (driver != nullptr && driver_manager != nullptr) {
                    driver_manager->AddDriver(driver);
                }
            }
        }
    }
}

} // namespace drivers
} // namespace triton
