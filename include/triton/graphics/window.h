#ifndef TRITON_GRAPHICS_WINDOW_H
#define TRITON_GRAPHICS_WINDOW_H

#include <triton/graphics/widget.h>

namespace triton {
namespace graphics {

class Window : public CompositeWidget {
public:
    Window(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
           uint8_t r, uint8_t g, uint8_t b);
    ~Window() override;

    void Draw(GraphicsContext* gc) override;
    void OnMouseDown(int32_t x, int32_t y, uint8_t button) override;
    void OnMouseUp(int32_t x, int32_t y, uint8_t button) override;
    void OnMouseMove(int32_t old_x, int32_t old_y, int32_t new_x, int32_t new_y) override;

private:
    bool dragging_;
};

} // namespace graphics
} // namespace triton

#endif // TRITON_GRAPHICS_WINDOW_H
