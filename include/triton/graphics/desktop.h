#ifndef TRITON_GRAPHICS_DESKTOP_H
#define TRITON_GRAPHICS_DESKTOP_H

#include <triton/graphics/widget.h>
#include <triton/drivers/mouse.h>

namespace triton {
namespace graphics {

class Desktop : public CompositeWidget, public drivers::MouseEventHandler {
public:
    Desktop(int32_t w, int32_t h, uint8_t r, uint8_t g, uint8_t b);
    ~Desktop() override;

    void Draw(GraphicsContext* gc) override;

    // MouseEventHandler interface
    void OnMouseDown(uint8_t button) override;
    void OnMouseUp(uint8_t button) override;
    void OnMouseMove(int32_t dx, int32_t dy) override;

    int32_t MouseX() const { return mouse_x_; }
    int32_t MouseY() const { return mouse_y_; }

private:
    int32_t mouse_x_;
    int32_t mouse_y_;
};

} // namespace graphics
} // namespace triton

#endif // TRITON_GRAPHICS_DESKTOP_H
