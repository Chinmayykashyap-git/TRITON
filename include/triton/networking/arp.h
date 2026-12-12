#ifndef TRITON_NETWORKING_ARP_H
#define TRITON_NETWORKING_ARP_H

#include <triton/common/types.h>
#include <triton/networking/ethernet.h>

namespace triton {
namespace networking {

struct AddressResolutionProtocolMessage {
    uint16_t hardware_type;
    uint16_t protocol;
    uint8_t  hardware_address_size;
    uint8_t  protocol_address_size;
    uint16_t command;

    uint64_t src_mac : 48;
    uint32_t src_ip;
    uint64_t dst_mac : 48;
    uint32_t dst_ip;
} __attribute__((packed));

static_assert(sizeof(AddressResolutionProtocolMessage) == 28, "ARP message must be 28 bytes");

class AddressResolutionProtocol : public EtherFrameHandler {
public:
    static constexpr size_t CACHE_SIZE = 128;

    explicit AddressResolutionProtocol(EtherFrameProvider* backend);
    ~AddressResolutionProtocol() override;

    bool OnEtherFrameReceived(uint8_t* payload, uint32_t size) override;

    void RequestMacAddress(uint32_t ip_be);
    uint64_t GetMacFromCache(uint32_t ip_be) const;
    uint64_t Resolve(uint32_t ip_be, uint32_t max_spin = 100000);
    void BroadcastMacAddress(uint32_t ip_be);
    void InsertCache(uint32_t ip_be, uint64_t mac_be);

private:
    uint32_t ip_cache_[CACHE_SIZE];
    uint64_t mac_cache_[CACHE_SIZE];
    size_t   num_cache_entries_;
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_ARP_H
