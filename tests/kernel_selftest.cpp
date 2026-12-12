#include "kernel_selftest.h"
#include <triton/core/console.h>
#include <triton/common/string.h>
#include <triton/networking/ipv4.h>
#include <triton/networking/http.h>
#include <triton/filesystem/partition.h>
#include <triton/filesystem/fat32.h>

namespace triton {
namespace tests {

namespace {
void Report(TestSummary& s, const char* name, bool ok) {
    if (ok) {
        ++s.passed;
        core::kprint("[TEST] PASS: ");
    } else {
        ++s.failed;
        core::kprint("[TEST] FAIL: ");
    }
    core::kprint(name);
    core::kprint("\n");
}

bool TestHeap(memory::MemoryManager& heap) {
    void* a = heap.Allocate(64);
    void* b = heap.Allocate(256);
    void* c = heap.Allocate(128);
    if (!a || !b || !c) return false;

    // Verify 16-byte alignment
    if ((reinterpret_cast<uintptr_t>(a) % 16) != 0 ||
        (reinterpret_cast<uintptr_t>(b) % 16) != 0 ||
        (reinterpret_cast<uintptr_t>(c) % 16) != 0) {
        return false;
    }

    memset(a, 0xAA, 64);
    memset(b, 0xBB, 256);
    heap.Free(b);
    heap.Free(a);
    heap.Free(c);

    return heap.ValidateHeap() && heap.GetStats().allocation_count == 0;
}

bool TestPhysicalFrames(memory::PhysicalFrameAllocator& pfa) {
    size_t before = pfa.FreeFrameCount();
    uintptr_t f1 = pfa.AllocateFrame();
    uintptr_t f2 = pfa.AllocateFrame();
    if (f1 == 0 || f2 == 0 || f1 == f2) return false;
    pfa.FreeFrame(f1);
    pfa.FreeFrame(f2);
    return pfa.FreeFrameCount() == before;
}

bool TestNetworkParsers() {
    // Test IPv4 RFC 1071 checksum on a known 20-byte header
    uint8_t ip_hdr[20] = {
        0x45, 0x00, 0x00, 0x73, 0x00, 0x00, 0x40, 0x00,
        0x40, 0x11, 0x00, 0x00, 0xC0, 0xA8, 0x00, 0x01,
        0xC0, 0xA8, 0x00, 0xC7
    };
    uint16_t csum = networking::InternetProtocolProvider::Checksum(
        reinterpret_cast<uint16_t*>(ip_hdr), 20);
    ip_hdr[10] = static_cast<uint8_t>(csum & 0xFF);
    ip_hdr[11] = static_cast<uint8_t>((csum >> 8) & 0xFF);
    if (networking::InternetProtocolProvider::Checksum(
            reinterpret_cast<uint16_t*>(ip_hdr), 20) != 0) {
        return false;
    }

    // Test HTTP GET builder & response parser
    char req[256];
    size_t req_len = networking::HttpClient::BuildGetRequest(req, sizeof(req), "example.com", "/");
    if (req_len == 0) return false;

    const char* raw_resp = "HTTP/1.0 200 OK\r\nContent-Length: 5\r\n\r\nHello";
    networking::HttpResponse resp =
        networking::HttpClient::ParseResponse(raw_resp, strlen(raw_resp));
    return resp.valid && resp.status_code == 200 && resp.body_length == 5;
}

bool TestFilesystemParsers() {
    // Synthetic MBR sector
    uint8_t mbr_buf[512];
    memset(mbr_buf, 0, sizeof(mbr_buf));
    mbr_buf[510] = 0x55;
    mbr_buf[511] = 0xAA;
    filesystem::MasterBootRecord mbr;
    if (!filesystem::MbrParser::ParseFromBuffer(mbr_buf, sizeof(mbr_buf), mbr)) {
        return false;
    }

    // Synthetic FAT32 BPB sector
    uint8_t bpb_buf[512];
    memset(bpb_buf, 0, sizeof(bpb_buf));
    filesystem::BiosParameterBlock32* bpb =
        reinterpret_cast<filesystem::BiosParameterBlock32*>(bpb_buf);
    bpb->bytes_per_sector    = 512;
    bpb->sectors_per_cluster = 8;
    bpb->reserved_sectors    = 32;
    bpb->fat_copies          = 2;
    bpb->table_size          = 1024;
    bpb->root_cluster        = 2;
    bpb_buf[510] = 0x55;
    bpb_buf[511] = 0xAA;

    filesystem::Fat32FileSystem fs;
    return fs.ParseBpb(bpb_buf, sizeof(bpb_buf), 2048);
}

} // namespace

TestSummary RunKernelSelfTests(memory::MemoryManager& heap,
                               memory::PhysicalFrameAllocator& pfa,
                               multitasking::TaskManager& tasks)
{
    TestSummary s = { 0, 0 };
    core::kprint("\n--- TRITON Kernel Self-Tests ---\n");
    Report(s, "Kernel Heap Alloc/Free/Coalesce", TestHeap(heap));
    Report(s, "Physical Frame Allocator", TestPhysicalFrames(pfa));
    Report(s, "Scheduler Initialization", tasks.TaskCount() >= 2);
    Report(s, "IPv4 Checksum & HTTP Parser", TestNetworkParsers());
    Report(s, "MBR & FAT32 BPB Parsers", TestFilesystemParsers());
    core::kprint("--- Self-Tests Complete: ");
    core::kprint_dec(static_cast<int32_t>(s.passed));
    core::kprint(" passed, ");
    core::kprint_dec(static_cast<int32_t>(s.failed));
    core::kprint(" failed ---\n\n");
    return s;
}

} // namespace tests
} // namespace triton
