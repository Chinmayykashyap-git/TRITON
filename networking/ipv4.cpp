#include <triton/networking/ipv4.h>
#include <triton/memory/heap.h>
#include <triton/common/string.h>

namespace triton {
namespace networking {

InternetProtocolHandler::InternetProtocolHandler(
    InternetProtocolProvider* backend, uint8_t protocol)
    : backend_(backend),
      ip_protocol_(protocol)
{
    if (backend_) {
        backend_->handlers_[protocol] = this;
    }
}

InternetProtocolHandler::~InternetProtocolHandler() {
    if (backend_ && backend_->handlers_[ip_protocol_] == this) {
        backend_->handlers_[ip_protocol_] = nullptr;
    }
}

bool InternetProtocolHandler::OnInternetProtocolReceived(uint32_t, uint32_t, uint8_t*, uint32_t) {
    return false;
}

void InternetProtocolHandler::Send(uint32_t dst_ip_be, uint8_t* payload, uint32_t size) {
    if (backend_) {
        backend_->Send(dst_ip_be, ip_protocol_, payload, size);
    }
}

InternetProtocolProvider::InternetProtocolProvider(EtherFrameProvider* backend,
                                                   AddressResolutionProtocol* arp,
                                                   uint32_t gateway_ip_be,
                                                   uint32_t subnet_mask_be)
    : EtherFrameHandler(backend, 0x0800),
      arp_(arp),
      gateway_ip_be_(gateway_ip_be),
      subnet_mask_be_(subnet_mask_be)
{
    for (int i = 0; i < 256; ++i) {
        handlers_[i] = nullptr;
    }
}

InternetProtocolProvider::~InternetProtocolProvider() {}

uint16_t InternetProtocolProvider::Checksum(uint16_t* data, uint32_t length_in_bytes) {
    uint32_t sum = 0;
    for (uint32_t i = 0; i < length_in_bytes / 2; ++i) {
        sum += Swap16(data[i]);
    }
    if (length_in_bytes % 2 != 0) {
        const uint8_t* bytes = reinterpret_cast<const uint8_t*>(data);
        sum += static_cast<uint16_t>(bytes[length_in_bytes - 1]) << 8;
    }
    while (sum & 0xFFFF0000U) {
        sum = (sum & 0xFFFFU) + (sum >> 16);
    }
    return Swap16(static_cast<uint16_t>(~sum & 0xFFFFU));
}

bool InternetProtocolProvider::OnEtherFrameReceived(uint8_t* payload, uint32_t size) {
    if (!payload || size < sizeof(InternetProtocolV4Message)) {
        return false;
    }

    InternetProtocolV4Message* ip = reinterpret_cast<InternetProtocolV4Message*>(payload);
    if (ip->version != 4) {
        return false;
    }

    uint32_t header_bytes = static_cast<uint32_t>(ip->header_length) * 4;
    if (header_bytes < sizeof(InternetProtocolV4Message) || header_bytes > size) {
        return false;
    }

    // Verify header checksum
    if (Checksum(reinterpret_cast<uint16_t*>(ip), header_bytes) != 0) {
        return false;
    }

    if (ip->dst_ip != backend_->GetIpAddress()) {
        return false;
    }

    uint32_t total_len = Swap16(ip->total_length);
    if (total_len > size) {
        total_len = size;
    }
    if (total_len < header_bytes) {
        return false;
    }

    bool send_back = false;
    if (handlers_[ip->protocol] != nullptr) {
        send_back = handlers_[ip->protocol]->OnInternetProtocolReceived(
            ip->src_ip, ip->dst_ip,
            payload + header_bytes,
            total_len - header_bytes);
    }

    if (send_back) {
        uint32_t tmp = ip->dst_ip;
        ip->dst_ip = ip->src_ip;
        ip->src_ip = tmp;
        ip->time_to_live = 0x40;
        ip->checksum = 0;
        ip->checksum = Checksum(reinterpret_cast<uint16_t*>(ip), header_bytes);
    }
    return send_back;
}

void InternetProtocolProvider::Send(uint32_t dst_ip_be, uint8_t protocol,
                                    uint8_t* data, uint32_t size)
{
    if (!data || size > 1480) return;

    uint32_t total_size = sizeof(InternetProtocolV4Message) + size;
    uint8_t* buffer = static_cast<uint8_t*>(memory::kmalloc(total_size));
    if (!buffer) return;

    InternetProtocolV4Message* msg = reinterpret_cast<InternetProtocolV4Message*>(buffer);
    msg->version          = 4;
    msg->header_length    = sizeof(InternetProtocolV4Message) / 4;
    msg->tos              = 0;
    msg->total_length     = Swap16(static_cast<uint16_t>(total_size));
    msg->ident            = 0x0100;
    msg->flags_and_offset = 0x0040; // Don't Fragment
    msg->time_to_live     = 0x40;
    msg->protocol         = protocol;
    msg->src_ip           = backend_->GetIpAddress();
    msg->dst_ip           = dst_ip_be;
    msg->checksum         = 0;
    msg->checksum         = Checksum(reinterpret_cast<uint16_t*>(msg),
                                     sizeof(InternetProtocolV4Message));

    memcpy(buffer + sizeof(InternetProtocolV4Message), data, size);

    // Route via gateway if destination is outside local subnet
    uint32_t route = dst_ip_be;
    if ((dst_ip_be & subnet_mask_be_) != (msg->src_ip & subnet_mask_be_)) {
        route = gateway_ip_be_;
    }

    if (arp_) {
        EtherFrameHandler::Send(arp_->Resolve(route), buffer, total_size);
    }
    memory::kfree(buffer);
}

} // namespace networking
} // namespace triton
