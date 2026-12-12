#ifndef TRITON_DRIVERS_MOUSE_H
#define TRITON_DRIVERS_MOUSE_H

#include <triton/common/types.h>
#include <triton/drivers/driver.h>
#include <triton/hal/port.h>
#include <triton/interrupts/interrupts.h>

namespace triton {
namespace drivers {

class MouseEventHandler {
public:
    MouseEventHandler();
    virtual ~MouseEventHandler();

    virtual void OnActivate();
    virtual void OnMouseDown(uint8_t button);
    virtual void OnMouseUp(uint8_t button);
    virtual void OnMouseMove(int32_t dx, int32_t dy);
};

class MouseDriver : public interrupts::InterruptHandler, public Driver {
public:
    MouseDriver(interrupts::InterruptManager* manager, MouseEventHandler* handler);
    ~MouseDriver() override;

    uint32_t HandleInterrupt(uint32_t esp) override;
    void Activate() override;

private:
    hal::Port8Bit data_port_;
    hal::Port8Bit command_port_;
    uint8_t buffer_[3];
    uint8_t offset_;
    uint8_t buttons_;
    MouseEventHandler* handler_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_MOUSE_H
