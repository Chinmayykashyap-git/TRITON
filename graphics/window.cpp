#include <triton/graphics/window.h>

namespace triton {
namespace graphics {

Window::Window(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
               uint8_t r, uint8_t g, uint8_t b)
    : CompositeWidget(parent, x, y, w, h, r, g, b),
      dragging_(false)
{}

Window::~Window() {}

void Window::Draw(GraphicsContext* gc) {
    CompositeWidget::Draw(gc);

    // Render a subtle 8-pixel title bar at top of window
    int32_t sx = 0, sy = 0;
    ModelToScreen(sx, sy);
    if (w_ > 2 && h_ > 8) {
        gc->FillRectangle(sx, sy, static_cast<uint32_t>(w_), 8, 0x54, 0x54, 0x54);
    }
}

void Window::OnMouseDown(int32_t x, int32_t y, uint8_t button) {
    dragging_ = (button == 1);
    CompositeWidget::OnMouseDown(x, y, button);
}

void Window::OnMouseUp(int32_t x, int32_t y, uint8_t button) {
    dragging_ = false;
    CompositeWidget::OnMouseUp(x, y, button);
}

void Window::OnMouseMove(int32_t old_x, int32_t old_y, int32_t new_x, int32_t new_y) {
    if (dragging_) {
        x_ += (new_x - old_x);
        y_ += (new_y - old_y);
    }
    CompositeWidget::OnMouseMove(old_x, old_y, new_x, new_y);
}

} // namespace graphics
} // namespace triton
