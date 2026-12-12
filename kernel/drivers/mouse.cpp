#include <triton/drivers/mouse.h>

namespace triton {
namespace drivers {

MouseEventHandler::MouseEventHandler() {}
MouseEventHandler::~MouseEventHandler() {}
void MouseEventHandler::OnActivate() {}
void MouseEventHandler::OnMouseDown(uint8_t) {}
void MouseEventHandler::OnMouseUp(uint8_t) {}
void MouseEventHandler::OnMouseMove(int32_t, int32_t) {}

MouseDriver::MouseDriver(interrupts::InterruptManager* manager,
                         MouseEventHandler* handler)
    : interrupts::InterruptHandler(manager, static_cast<uint8_t>(manager->HardwareInterruptOffset() + 12)),
      data_port_(0x60),
      command_port_(0x64),
      offset_(0),
      buttons_(0),
      handler_(handler)
{
    buffer_[0] = 0;
    buffer_[1] = 0;
    buffer_[2] = 0;
}

MouseDriver::~MouseDriver() {}

void MouseDriver::Activate() {
    offset_ = 0;
    buttons_ = 0;

    if (handler_) {
        handler_->OnActivate();
    }

    command_port_.Write(0xA8); // Enable auxiliary PS/2 mouse device
    command_port_.Write(0x20); // Get current command byte
    uint8_t status = static_cast<uint8_t>(data_port_.Read() | 2);
    command_port_.Write(0x60); // Set command byte
    data_port_.Write(status);

    command_port_.Write(0xD4); // Write next byte to auxiliary device
    data_port_.Write(0xF4);    // Enable packet streaming
    data_port_.Read();         // Consume ACK
}

uint32_t MouseDriver::HandleInterrupt(uint32_t esp) {
    uint8_t status = command_port_.Read();
    if (!(status & 0x20)) {
        return esp;
    }

    buffer_[offset_] = data_port_.Read();
    offset_ = static_cast<uint8_t>((offset_ + 1) % 3);

    if (offset_ == 0 && handler_) {
        if (buffer_[1] != 0 || buffer_[2] != 0) {
            int32_t dx = static_cast<int8_t>(buffer_[1]);
            int32_t dy = -static_cast<int8_t>(buffer_[2]);
            handler_->OnMouseMove(dx, dy);
        }

        for (uint8_t i = 0; i < 3; ++i) {
            uint8_t mask = static_cast<uint8_t>(1 << i);
            if ((buffer_[0] & mask) != (buttons_ & mask)) {
                if (buttons_ & mask) {
                    handler_->OnMouseUp(static_cast<uint8_t>(i + 1));
                } else {
                    handler_->OnMouseDown(static_cast<uint8_t>(i + 1));
                }
            }
        }
        buttons_ = buffer_[0];
    }

    return esp;
}

} // namespace drivers
} // namespace triton
