#ifndef TRITON_DRIVERS_VGA_H
#define TRITON_DRIVERS_VGA_H

#include <triton/common/types.h>
#include <triton/hal/port.h>
#include <triton/graphics/graphics_context.h>

namespace triton {
namespace drivers {

class VideoGraphicsArray : public graphics::GraphicsContext {
public:
    VideoGraphicsArray();
    ~VideoGraphicsArray() override;

    bool SupportsMode(uint32_t width, uint32_t height, uint32_t color_depth) const;
    bool SetMode(uint32_t width, uint32_t height, uint32_t color_depth);

    void PutPixel(int32_t x, int32_t y, uint8_t r, uint8_t g, uint8_t b) override;
    void PutPixelIndex(int32_t x, int32_t y, uint8_t color_index);
    void FillRectangle(int32_t x, int32_t y, uint32_t w, uint32_t h,
                       uint8_t r, uint8_t g, uint8_t b) override;
    void Clear(uint8_t r, uint8_t g, uint8_t b) override;

    uint32_t Width() const override { return width_; }
    uint32_t Height() const override { return height_; }

private:
    void WriteRegisters(uint8_t* registers);
    uint8_t* GetFrameBufferSegment();
    uint8_t GetColorIndex(uint8_t r, uint8_t g, uint8_t b) const;

    hal::Port8Bit misc_port_;
    hal::Port8Bit crtc_index_port_;
    hal::Port8Bit crtc_data_port_;
    hal::Port8Bit sequencer_index_port_;
    hal::Port8Bit sequencer_data_port_;
    hal::Port8Bit graphics_controller_index_port_;
    hal::Port8Bit graphics_controller_data_port_;
    hal::Port8Bit attribute_controller_index_port_;
    hal::Port8Bit attribute_controller_read_port_;
    hal::Port8Bit attribute_controller_write_port_;
    hal::Port8Bit attribute_controller_reset_port_;

    uint32_t width_;
    uint32_t height_;
};

} // namespace drivers
} // namespace triton

#endif // TRITON_DRIVERS_VGA_H
