#ifndef TRITON_NETWORKING_IPV4_H
#define TRITON_NETWORKING_IPV4_H

#include <triton/common/types.h>
#include <triton/networking/ethernet.h>
#include <triton/networking/arp.h>

namespace triton {
namespace networking {

struct InternetProtocolV4Message {
    uint8_t  header_length : 4;
    uint8_t  version : 4;
    uint8_t  tos;
    uint16_t total_length;

    uint16_t ident;
    uint16_t flags_and_offset;

    uint8_t  time_to_live;
    uint8_t  protocol;
    uint16_t checksum;

    uint32_t src_ip;
    uint32_t dst_ip;
} __attribute__((packed));

static_assert(sizeof(InternetProtocolV4Message) == 20, "IPv4 header must be 20 bytes");

class InternetProtocolProvider;

class InternetProtocolHandler {
public:
    InternetProtocolHandler(InternetProtocolProvider* backend, uint8_t protocol);
    virtual ~InternetProtocolHandler();

    virtual bool OnInternetProtocolReceived(uint32_t src_ip_be, uint32_t dst_ip_be,
                                            uint8_t* payload, uint32_t size);
    void Send(uint32_t dst_ip_be, uint8_t* payload, uint32_t size);

protected:
    InternetProtocolProvider* backend_;
    uint8_t ip_protocol_;
};

class InternetProtocolProvider : public EtherFrameHandler {
    friend class InternetProtocolHandler;

public:
    InternetProtocolProvider(EtherFrameProvider* backend,
                             AddressResolutionProtocol* arp,
                             uint32_t gateway_ip_be,
                             uint32_t subnet_mask_be);
    ~InternetProtocolProvider() override;

    bool OnEtherFrameReceived(uint8_t* payload, uint32_t size) override;
    void Send(uint32_t dst_ip_be, uint8_t protocol, uint8_t* data, uint32_t size);

    static uint16_t Checksum(uint16_t* data, uint32_t length_in_bytes);

private:
    InternetProtocolHandler* handlers_[256];
    AddressResolutionProtocol* arp_;
    uint32_t gateway_ip_be_;
    uint32_t subnet_mask_be_;
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_IPV4_H
