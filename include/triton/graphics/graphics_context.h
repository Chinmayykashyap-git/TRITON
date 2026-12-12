#ifndef TRITON_GRAPHICS_GRAPHICS_CONTEXT_H
#define TRITON_GRAPHICS_GRAPHICS_CONTEXT_H

#include <triton/common/types.h>

namespace triton {
namespace graphics {

class GraphicsContext {
public:
    virtual ~GraphicsContext() {}

    virtual void PutPixel(int32_t x, int32_t y, uint8_t r, uint8_t g, uint8_t b) = 0;
    virtual void FillRectangle(int32_t x, int32_t y, uint32_t w, uint32_t h,
                               uint8_t r, uint8_t g, uint8_t b) = 0;
    virtual void Clear(uint8_t r, uint8_t g, uint8_t b) = 0;
    virtual uint32_t Width() const = 0;
    virtual uint32_t Height() const = 0;
};

} // namespace graphics
} // namespace triton

#endif // TRITON_GRAPHICS_GRAPHICS_CONTEXT_H
