#ifndef TRITON_GDT_GDT_H
#define TRITON_GDT_GDT_H

#include <triton/common/types.h>

namespace triton {
namespace gdt {

class GlobalDescriptorTable {
public:
    class SegmentDescriptor {
    public:
        SegmentDescriptor(uint32_t base, uint32_t limit, uint8_t type);
        uint32_t Base() const;
        uint32_t Limit() const;

    private:
        uint16_t limit_lo_;
        uint16_t base_lo_;
        uint8_t  base_hi_;
        uint8_t  type_;
        uint8_t  flags_limit_hi_;
        uint8_t  base_vhi_;
    } __attribute__((packed));

    GlobalDescriptorTable();
    ~GlobalDescriptorTable();

    uint16_t CodeSegmentSelector() const;
    uint16_t DataSegmentSelector() const;

private:
    SegmentDescriptor null_segment_selector_;
    SegmentDescriptor unused_segment_selector_;
    SegmentDescriptor code_segment_selector_;
    SegmentDescriptor data_segment_selector_;
};

static_assert(sizeof(GlobalDescriptorTable::SegmentDescriptor) == 8,
              "x86 GDT SegmentDescriptor must be 8 bytes");

} // namespace gdt
} // namespace triton

#endif // TRITON_GDT_GDT_H
