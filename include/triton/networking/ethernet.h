#ifndef TRITON_NETWORKING_ETHERNET_H
#define TRITON_NETWORKING_ETHERNET_H

#include <triton/common/types.h>
#include <triton/drivers/amd_am79c973.h>

namespace triton {
namespace networking {

struct EtherFrameHeader {
    uint64_t dst_mac_be : 48;
    uint64_t src_mac_be : 48;
    uint16_t ether_type_be;
} __attribute__((packed));

static_assert(sizeof(EtherFrameHeader) == 14, "Ethernet II header must be 14 bytes");

class EtherFrameProvider;

class EtherFrameHandler {
public:
    EtherFrameHandler(EtherFrameProvider* backend, uint16_t ether_type);
    virtual ~EtherFrameHandler();

    virtual bool OnEtherFrameReceived(uint8_t* payload, uint32_t size);
    void Send(uint64_t dst_mac_be, uint8_t* data, uint32_t size);
    uint32_t GetIpAddress() const;

protected:
    EtherFrameProvider* backend_;
    uint16_t ether_type_be_;
};

class EtherFrameProvider : public drivers::RawDataHandler {
    friend class EtherFrameHandler;

public:
    explicit EtherFrameProvider(drivers::AmdAm79c973* backend);
    ~EtherFrameProvider() override;

    bool OnRawDataReceived(uint8_t* buffer, uint32_t size) override;
    void Send(uint64_t dst_mac_be, uint16_t ether_type_be, uint8_t* buffer, uint32_t size);

    uint64_t GetMacAddress() const;
    uint32_t GetIpAddress() const;

private:
    static constexpr size_t MAX_HANDLERS = 16;
    struct HandlerEntry {
        uint16_t ether_type_be;
        EtherFrameHandler* handler;
    };
    HandlerEntry handlers_[MAX_HANDLERS];
};

inline uint16_t Swap16(uint16_t v) {
    return static_cast<uint16_t>((v >> 8) | (v << 8));
}

inline uint32_t Swap32(uint32_t v) {
    return ((v & 0x000000FFU) << 24) |
           ((v & 0x0000FF00U) << 8)  |
           ((v & 0x00FF0000U) >> 8)  |
           ((v & 0xFF000000U) >> 24);
}

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_ETHERNET_H
