#ifndef TRITON_DRIVERS_KEYBOARD_H
#define TRITON_DRIVERS_KEYBOARD_H

#include <triton/common/types.h>
#include <triton/drivers/driver.h>
#include <triton/hal/port.h>
#include <triton/interrupts/interrupts.h>

namespace triton {
namespace drivers {

class KeyboardEventHandler {
public:
    KeyboardEventHandler();
    virtual ~KeyboardEventHandler();

    virtual void OnKeyDown(char c);
    virtual void OnKeyUp(char c);
};

class KeyboardDriver : public interrupts::InterruptHandler, public Driver {
public:
    static constexpr size_t BUFFER_SIZE = 256;

    KeyboardDriver(interrupts::InterruptManager* manager, KeyboardEventHandler* handler);
    ~KeyboardDriver() override;

    uint32_t HandleInterrupt(uint32_t esp) override;
    void Activate() override;

    bool HasBufferedChar() const;
    char PopChar();

private:
    void PushChar(char c);
    char TranslateScancode(uint8_t scancode, bool shift) const;

    hal::Port8Bit data_port_;
    hal::Port8Bit command_port_;
    KeyboardEventHandler* handler_;
    bool shift_pressed_;

    char buffer_[BUFFER_SIZE];
    volatile size_t head_;
    volatile size_t tail_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_KEYBOARD_H
