#include <triton/networking/icmp.h>
#include <triton/core/console.h>

namespace triton {
namespace networking {

InternetControlMessageProtocol::InternetControlMessageProtocol(
    InternetProtocolProvider* backend)
    : InternetProtocolHandler(backend, 0x01)
{}

InternetControlMessageProtocol::~InternetControlMessageProtocol() {}

bool InternetControlMessageProtocol::OnInternetProtocolReceived(
    uint32_t src_ip_be, uint32_t, uint8_t* payload, uint32_t size)
{
    if (!payload || size < sizeof(InternetControlMessageProtocolMessage)) {
        return false;
    }

    InternetControlMessageProtocolMessage* msg =
        reinterpret_cast<InternetControlMessageProtocolMessage*>(payload);

    switch (msg->type) {
        case 0: // Echo Reply
            core::kprint("[ICMP] Echo Reply received from ");
            core::kprint_hex(src_ip_be);
            core::kprint("\n");
            return false;

        case 8: // Echo Request
            msg->type = 0; // Echo Reply
            msg->checksum = 0;
            msg->checksum = InternetProtocolProvider::Checksum(
                reinterpret_cast<uint16_t*>(msg), size);
            return true;

        default:
            return false;
    }
}

void InternetControlMessageProtocol::RequestEchoReply(uint32_t ip_be) {
    InternetControlMessageProtocolMessage icmp;
    icmp.type     = 8; // Echo Request
    icmp.code     = 0;
    icmp.data     = 0x3713;
    icmp.checksum = 0;
    icmp.checksum = InternetProtocolProvider::Checksum(
        reinterpret_cast<uint16_t*>(&icmp), sizeof(icmp));

    Send(ip_be, reinterpret_cast<uint8_t*>(&icmp), sizeof(icmp));
}

} // namespace networking
} // namespace triton
