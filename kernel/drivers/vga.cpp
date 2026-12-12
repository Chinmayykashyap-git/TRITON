#include <triton/drivers/vga.h>

namespace triton {
namespace drivers {

VideoGraphicsArray::VideoGraphicsArray()
    : misc_port_(0x3C2),
      crtc_index_port_(0x3D4),
      crtc_data_port_(0x3D5),
      sequencer_index_port_(0x3C4),
      sequencer_data_port_(0x3C5),
      graphics_controller_index_port_(0x3CE),
      graphics_controller_data_port_(0x3CF),
      attribute_controller_index_port_(0x3C0),
      attribute_controller_read_port_(0x3C1),
      attribute_controller_write_port_(0x3C0),
      attribute_controller_reset_port_(0x3DA),
      width_(320),
      height_(200)
{}

VideoGraphicsArray::~VideoGraphicsArray() {}

void VideoGraphicsArray::WriteRegisters(uint8_t* registers) {
    misc_port_.Write(*(registers++));

    for (uint8_t i = 0; i < 5; ++i) {
        sequencer_index_port_.Write(i);
        sequencer_data_port_.Write(*(registers++));
    }

    // Unlock CRTC registers
    crtc_index_port_.Write(0x03);
    crtc_data_port_.Write(static_cast<uint8_t>(crtc_data_port_.Read() | 0x80));
    crtc_index_port_.Write(0x11);
    crtc_data_port_.Write(static_cast<uint8_t>(crtc_data_port_.Read() & ~0x80));

    registers[0x03] = static_cast<uint8_t>(registers[0x03] | 0x80);
    registers[0x11] = static_cast<uint8_t>(registers[0x11] & ~0x80);

    for (uint8_t i = 0; i < 25; ++i) {
        crtc_index_port_.Write(i);
        crtc_data_port_.Write(*(registers++));
    }

    for (uint8_t i = 0; i < 9; ++i) {
        graphics_controller_index_port_.Write(i);
        graphics_controller_data_port_.Write(*(registers++));
    }

    for (uint8_t i = 0; i < 21; ++i) {
        attribute_controller_reset_port_.Read();
        attribute_controller_index_port_.Write(i);
        attribute_controller_write_port_.Write(*(registers++));
    }

    attribute_controller_reset_port_.Read();
    attribute_controller_index_port_.Write(0x20);
}

bool VideoGraphicsArray::SupportsMode(uint32_t width, uint32_t height, uint32_t color_depth) const {
    return width == 320 && height == 200 && color_depth == 8;
}

bool VideoGraphicsArray::SetMode(uint32_t width, uint32_t height, uint32_t color_depth) {
    if (!SupportsMode(width, height, color_depth)) {
        return false;
    }

    // Standard VGA Mode 13h (320x200, 256-color linear framebuffer at 0xA0000)
    static uint8_t mode_320x200x256[] = {
        /* MISC */
        0x63,
        /* SEQ */
        0x03, 0x01, 0x0F, 0x00, 0x0E,
        /* CRTC */
        0x5F, 0x4F, 0x50, 0x82, 0x54, 0x80, 0xBF, 0x1F,
        0x00, 0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x9C, 0x0E, 0x8F, 0x28, 0x40, 0x96, 0xB9, 0xA3,
        0xFF,
        /* GC */
        0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x05, 0x0F,
        0xFF,
        /* AC */
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
        0x41, 0x00, 0x0F, 0x00, 0x00
    };

    WriteRegisters(mode_320x200x256);
    width_ = width;
    height_ = height;
    return true;
}

uint8_t* VideoGraphicsArray::GetFrameBufferSegment() {
    graphics_controller_index_port_.Write(0x06);
    uint8_t segment_number = static_cast<uint8_t>(graphics_controller_data_port_.Read() & (3 << 2));
    switch (segment_number) {
        case 0 << 2: return reinterpret_cast<uint8_t*>(0x00000);
        case 1 << 2: return reinterpret_cast<uint8_t*>(0xA0000);
        case 2 << 2: return reinterpret_cast<uint8_t*>(0xB0000);
        case 3 << 2: return reinterpret_cast<uint8_t*>(0xB8000);
        default:     return reinterpret_cast<uint8_t*>(0xA0000);
    }
}

uint8_t VideoGraphicsArray::GetColorIndex(uint8_t r, uint8_t g, uint8_t b) const {
    if (r == 0x00 && g == 0x00 && b == 0x00) return 0x00; // Black
    if (r == 0x00 && g == 0x00 && b == 0xA8) return 0x01; // Blue
    if (r == 0x00 && g == 0xA8 && b == 0x00) return 0x02; // Green
    if (r == 0x00 && g == 0xA8 && b == 0xA8) return 0x03; // Cyan
    if (r == 0xA8 && g == 0x00 && b == 0x00) return 0x04; // Red
    if (r == 0xA8 && g == 0x00 && b == 0xA8) return 0x05; // Magenta
    if (r == 0xA8 && g == 0x54 && b == 0x00) return 0x06; // Brown
    if (r == 0xA8 && g == 0xA8 && b == 0xA8) return 0x07; // Light Grey
    if (r == 0x54 && g == 0x54 && b == 0x54) return 0x08; // Dark Grey
    if (r == 0xFF && g == 0xFF && b == 0xFF) return 0x3F; // White
    // Fallback approximate mapping to standard 16-color VGA palette
    uint8_t idx = 0;
    if (r >= 0x80) idx |= 0x04;
    if (g >= 0x80) idx |= 0x02;
    if (b >= 0x80) idx |= 0x01;
    if (r >= 0xC0 || g >= 0xC0 || b >= 0xC0) idx |= 0x08;
    return idx;
}

void VideoGraphicsArray::PutPixelIndex(int32_t x, int32_t y, uint8_t color_index) {
    if (x < 0 || y < 0 ||
        static_cast<uint32_t>(x) >= width_ ||
        static_cast<uint32_t>(y) >= height_) {
        return;
    }
    uint8_t* pixel_address = GetFrameBufferSegment() + width_ * y + x;
    *pixel_address = color_index;
}

void VideoGraphicsArray::PutPixel(int32_t x, int32_t y, uint8_t r, uint8_t g, uint8_t b) {
    PutPixelIndex(x, y, GetColorIndex(r, g, b));
}

void VideoGraphicsArray::FillRectangle(int32_t x, int32_t y, uint32_t w, uint32_t h,
                                       uint8_t r, uint8_t g, uint8_t b)
{
    uint8_t color = GetColorIndex(r, g, b);
    for (int32_t py = y; py < y + static_cast<int32_t>(h); ++py) {
        for (int32_t px = x; px < x + static_cast<int32_t>(w); ++px) {
            PutPixelIndex(px, py, color);
        }
    }
}

void VideoGraphicsArray::Clear(uint8_t r, uint8_t g, uint8_t b) {
    FillRectangle(0, 0, width_, height_, r, g, b);
}

} // namespace drivers
} // namespace triton
