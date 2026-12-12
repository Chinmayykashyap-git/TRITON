#ifndef TRITON_NETWORKING_ICMP_H
#define TRITON_NETWORKING_ICMP_H

#include <triton/common/types.h>
#include <triton/networking/ipv4.h>

namespace triton {
namespace networking {

struct InternetControlMessageProtocolMessage {
    uint8_t  type;
    uint8_t  code;
    uint16_t checksum;
    uint32_t data;
} __attribute__((packed));

static_assert(sizeof(InternetControlMessageProtocolMessage) == 8, "ICMP header must be 8 bytes");

class InternetControlMessageProtocol : public InternetProtocolHandler {
public:
    explicit InternetControlMessageProtocol(InternetProtocolProvider* backend);
    ~InternetControlMessageProtocol() override;

    bool OnInternetProtocolReceived(uint32_t src_ip_be, uint32_t dst_ip_be,
                                    uint8_t* payload, uint32_t size) override;
    void RequestEchoReply(uint32_t ip_be);
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_ICMP_H
