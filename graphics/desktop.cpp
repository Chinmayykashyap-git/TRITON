#include <triton/graphics/desktop.h>

namespace triton {
namespace graphics {

Desktop::Desktop(int32_t w, int32_t h, uint8_t r, uint8_t g, uint8_t b)
    : CompositeWidget(nullptr, 0, 0, w, h, r, g, b),
      mouse_x_(w / 2),
      mouse_y_(h / 2)
{}

Desktop::~Desktop() {}

void Desktop::Draw(GraphicsContext* gc) {
    CompositeWidget::Draw(gc);

    // Render crosshair mouse cursor
    for (int32_t i = -4; i <= 4; ++i) {
        gc->PutPixel(mouse_x_ + i, mouse_y_, 0xFF, 0xFF, 0xFF);
        gc->PutPixel(mouse_x_, mouse_y_ + i, 0xFF, 0xFF, 0xFF);
    }
}

void Desktop::OnMouseDown(uint8_t button) {
    CompositeWidget::OnMouseDown(mouse_x_, mouse_y_, button);
}

void Desktop::OnMouseUp(uint8_t button) {
    CompositeWidget::OnMouseUp(mouse_x_, mouse_y_, button);
}

void Desktop::OnMouseMove(int32_t dx, int32_t dy) {
    int32_t new_x = mouse_x_ + dx;
    int32_t new_y = mouse_y_ + dy;

    if (new_x < 0) new_x = 0;
    if (new_x >= w_) new_x = w_ - 1;
    if (new_y < 0) new_y = 0;
    if (new_y >= h_) new_y = h_ - 1;

    CompositeWidget::OnMouseMove(mouse_x_, mouse_y_, new_x, new_y);

    mouse_x_ = new_x;
    mouse_y_ = new_y;
}

} // namespace graphics
} // namespace triton
