#include <triton/gdt/gdt.h>

namespace triton {
namespace gdt {

namespace {
struct Gdtr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));
} // namespace

GlobalDescriptorTable::GlobalDescriptorTable()
    : null_segment_selector_(0, 0, 0),
      unused_segment_selector_(0, 0, 0),
      code_segment_selector_(0, 64 * 1024 * 1024, 0x9A), // Ring 0, Execute/Read
      data_segment_selector_(0, 64 * 1024 * 1024, 0x92)  // Ring 0, Read/Write
{
    Gdtr gdtr;
    gdtr.base = reinterpret_cast<uint32_t>(this);
    gdtr.limit = static_cast<uint16_t>(sizeof(GlobalDescriptorTable) - 1);

    __asm__ volatile("lgdt (%0)" : : "r"(&gdtr));

    // Reload segment registers: far jump reloads CS, mov reloads DS/ES/FS/GS/SS
    const uint16_t code_sel = CodeSegmentSelector();
    const uint16_t data_sel = DataSegmentSelector();

    __asm__ volatile(
        "mov %0, %%ds\n\t"
        "mov %0, %%es\n\t"
        "mov %0, %%fs\n\t"
        "mov %0, %%gs\n\t"
        "mov %0, %%ss\n\t"
        "pushl %1\n\t"
        "pushl $1f\n\t"
        "lret\n\t"
        "1:\n\t"
        :
        : "r"(data_sel), "r"(static_cast<uint32_t>(code_sel))
        : "memory"
    );
}

GlobalDescriptorTable::~GlobalDescriptorTable() {}

uint16_t GlobalDescriptorTable::DataSegmentSelector() const {
    return static_cast<uint16_t>(
        reinterpret_cast<const uint8_t*>(&data_segment_selector_) -
        reinterpret_cast<const uint8_t*>(this)
    );
}

uint16_t GlobalDescriptorTable::CodeSegmentSelector() const {
    return static_cast<uint16_t>(
        reinterpret_cast<const uint8_t*>(&code_segment_selector_) -
        reinterpret_cast<const uint8_t*>(this)
    );
}

GlobalDescriptorTable::SegmentDescriptor::SegmentDescriptor(
    uint32_t base, uint32_t limit, uint8_t type)
{
    uint8_t* target = reinterpret_cast<uint8_t*>(this);

    if (limit <= 65536) {
        // 16-bit / byte granularity
        target[6] = 0x40;
    } else {
        // 4 KiB page granularity
        if ((limit & 0xFFF) != 0xFFF) {
            limit = (limit >> 12) - 1;
        } else {
            limit = limit >> 12;
        }
        target[6] = 0xC0;
    }

    target[0] = static_cast<uint8_t>(limit & 0xFF);
    target[1] = static_cast<uint8_t>((limit >> 8) & 0xFF);
    target[6] |= static_cast<uint8_t>((limit >> 16) & 0x0F);

    target[2] = static_cast<uint8_t>(base & 0xFF);
    target[3] = static_cast<uint8_t>((base >> 8) & 0xFF);
    target[4] = static_cast<uint8_t>((base >> 16) & 0xFF);
    target[7] = static_cast<uint8_t>((base >> 24) & 0xFF);

    target[5] = type;
}

uint32_t GlobalDescriptorTable::SegmentDescriptor::Base() const {
    const uint8_t* target = reinterpret_cast<const uint8_t*>(this);
    uint32_t result = target[7];
    result = (result << 8) + target[4];
    result = (result << 8) + target[3];
    result = (result << 8) + target[2];
    return result;
}

uint32_t GlobalDescriptorTable::SegmentDescriptor::Limit() const {
    const uint8_t* target = reinterpret_cast<const uint8_t*>(this);
    uint32_t result = target[6] & 0x0F;
    result = (result << 8) + target[1];
    result = (result << 8) + target[0];

    if ((target[6] & 0xC0) == 0xC0) {
        result = (result << 12) | 0xFFF;
    }
    return result;
}

} // namespace gdt
} // namespace triton
