#ifndef TRITON_GRAPHICS_WIDGET_H
#define TRITON_GRAPHICS_WIDGET_H

#include <triton/common/types.h>
#include <triton/graphics/graphics_context.h>
#include <triton/drivers/keyboard.h>

namespace triton {
namespace graphics {

class Widget : public drivers::KeyboardEventHandler {
public:
    Widget(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
           uint8_t r, uint8_t g, uint8_t b);
    ~Widget() override;

    virtual void GetFocus(Widget* widget);
    virtual void ModelToScreen(int32_t& x, int32_t& y) const;
    virtual bool ContainsCoordinate(int32_t x, int32_t y) const;

    virtual void Draw(GraphicsContext* gc);
    virtual void OnMouseDown(int32_t x, int32_t y, uint8_t button);
    virtual void OnMouseUp(int32_t x, int32_t y, uint8_t button);
    virtual void OnMouseMove(int32_t old_x, int32_t old_y, int32_t new_x, int32_t new_y);

protected:
    Widget* parent_;
    int32_t x_;
    int32_t y_;
    int32_t w_;
    int32_t h_;
    uint8_t r_;
    uint8_t g_;
    uint8_t b_;
    bool focusable_;
};

class CompositeWidget : public Widget {
public:
    static constexpr size_t MAX_CHILDREN = 64;

    CompositeWidget(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
                    uint8_t r, uint8_t g, uint8_t b);
    ~CompositeWidget() override;

    void GetFocus(Widget* widget) override;
    virtual bool AddChild(Widget* child);

    void Draw(GraphicsContext* gc) override;
    void OnMouseDown(int32_t x, int32_t y, uint8_t button) override;
    void OnMouseUp(int32_t x, int32_t y, uint8_t button) override;
    void OnMouseMove(int32_t old_x, int32_t old_y, int32_t new_x, int32_t new_y) override;
    void OnKeyDown(char c) override;
    void OnKeyUp(char c) override;

protected:
    Widget* children_[MAX_CHILDREN];
    size_t num_children_;
    Widget* focused_child_;
};

} // namespace graphics
} // namespace triton

#endif // TRITON_GRAPHICS_WIDGET_H
