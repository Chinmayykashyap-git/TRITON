#include <triton/graphics/widget.h>

namespace triton {
namespace graphics {

Widget::Widget(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
               uint8_t r, uint8_t g, uint8_t b)
    : parent_(parent),
      x_(x), y_(y), w_(w), h_(h),
      r_(r), g_(g), b_(b),
      focusable_(true)
{}

Widget::~Widget() {}

void Widget::GetFocus(Widget* widget) {
    if (parent_ != nullptr) {
        parent_->GetFocus(widget);
    }
}

void Widget::ModelToScreen(int32_t& x, int32_t& y) const {
    if (parent_ != nullptr) {
        parent_->ModelToScreen(x, y);
    }
    x += x_;
    y += y_;
}

bool Widget::ContainsCoordinate(int32_t x, int32_t y) const {
    return x >= x_ && x < x_ + w_ && y >= y_ && y < y_ + h_;
}

void Widget::Draw(GraphicsContext* gc) {
    int32_t sx = 0, sy = 0;
    ModelToScreen(sx, sy);
    gc->FillRectangle(sx, sy, static_cast<uint32_t>(w_), static_cast<uint32_t>(h_), r_, g_, b_);
}

void Widget::OnMouseDown(int32_t, int32_t, uint8_t button) {
    if (focusable_ && button == 1) {
        GetFocus(this);
    }
}

void Widget::OnMouseUp(int32_t, int32_t, uint8_t) {}
void Widget::OnMouseMove(int32_t, int32_t, int32_t, int32_t) {}

CompositeWidget::CompositeWidget(Widget* parent, int32_t x, int32_t y, int32_t w, int32_t h,
                                 uint8_t r, uint8_t g, uint8_t b)
    : Widget(parent, x, y, w, h, r, g, b),
      num_children_(0),
      focused_child_(nullptr)
{
    for (size_t i = 0; i < MAX_CHILDREN; ++i) {
        children_[i] = nullptr;
    }
}

CompositeWidget::~CompositeWidget() {}

void CompositeWidget::GetFocus(Widget* widget) {
    focused_child_ = widget;
    if (parent_ != nullptr) {
        parent_->GetFocus(this);
    }
}

bool CompositeWidget::AddChild(Widget* child) {
    if (!child || num_children_ >= MAX_CHILDREN) {
        return false;
    }
    children_[num_children_++] = child;
    return true;
}

void CompositeWidget::Draw(GraphicsContext* gc) {
    Widget::Draw(gc);
    for (size_t i = num_children_; i > 0; --i) {
        children_[i - 1]->Draw(gc);
    }
}

void CompositeWidget::OnMouseDown(int32_t x, int32_t y, uint8_t button) {
    for (size_t i = 0; i < num_children_; ++i) {
        if (children_[i]->ContainsCoordinate(x - x_, y - y_)) {
            children_[i]->OnMouseDown(x - x_, y - y_, button);
            break;
        }
    }
}

void CompositeWidget::OnMouseUp(int32_t x, int32_t y, uint8_t button) {
    for (size_t i = 0; i < num_children_; ++i) {
        if (children_[i]->ContainsCoordinate(x - x_, y - y_)) {
            children_[i]->OnMouseUp(x - x_, y - y_, button);
            break;
        }
    }
}

void CompositeWidget::OnMouseMove(int32_t old_x, int32_t old_y, int32_t new_x, int32_t new_y) {
    int32_t first_child = -1;
    for (size_t i = 0; i < num_children_; ++i) {
        if (children_[i]->ContainsCoordinate(old_x - x_, old_y - y_)) {
            children_[i]->OnMouseMove(old_x - x_, old_y - y_, new_x - x_, new_y - y_);
            first_child = static_cast<int32_t>(i);
            break;
        }
    }
    for (size_t i = 0; i < num_children_; ++i) {
        if (children_[i]->ContainsCoordinate(new_x - x_, new_y - y_)) {
            if (static_cast<int32_t>(i) != first_child) {
                children_[i]->OnMouseMove(old_x - x_, old_y - y_, new_x - x_, new_y - y_);
            }
            break;
        }
    }
}

void CompositeWidget::OnKeyDown(char c) {
    if (focused_child_ != nullptr) {
        focused_child_->OnKeyDown(c);
    }
}

void CompositeWidget::OnKeyUp(char c) {
    if (focused_child_ != nullptr) {
        focused_child_->OnKeyUp(c);
    }
}

} // namespace graphics
} // namespace triton
