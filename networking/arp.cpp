#include <triton/networking/arp.h>

namespace triton {
namespace networking {

AddressResolutionProtocol::AddressResolutionProtocol(EtherFrameProvider* backend)
    : EtherFrameHandler(backend, 0x0806),
      num_cache_entries_(0)
{
    for (size_t i = 0; i < CACHE_SIZE; ++i) {
        ip_cache_[i] = 0;
        mac_cache_[i] = 0;
    }
}

AddressResolutionProtocol::~AddressResolutionProtocol() {}

void AddressResolutionProtocol::InsertCache(uint32_t ip_be, uint64_t mac_be) {
    for (size_t i = 0; i < num_cache_entries_; ++i) {
        if (ip_cache_[i] == ip_be) {
            mac_cache_[i] = mac_be;
            return;
        }
    }
    if (num_cache_entries_ < CACHE_SIZE) {
        ip_cache_[num_cache_entries_]  = ip_be;
        mac_cache_[num_cache_entries_] = mac_be;
        ++num_cache_entries_;
    }
}

bool AddressResolutionProtocol::OnEtherFrameReceived(uint8_t* payload, uint32_t size) {
    if (!payload || size < sizeof(AddressResolutionProtocolMessage)) {
        return false;
    }

    AddressResolutionProtocolMessage* arp =
        reinterpret_cast<AddressResolutionProtocolMessage*>(payload);

    if (arp->hardware_type == 0x0100 && // Ethernet (big-endian 0x0001)
        arp->protocol == 0x0008 &&      // IPv4 (big-endian 0x0800)
        arp->hardware_address_size == 6 &&
        arp->protocol_address_size == 4 &&
        arp->dst_ip == backend_->GetIpAddress()) {

        switch (arp->command) {
            case 0x0100: // Request
                arp->command = 0x0200; // Reply
                arp->dst_ip  = arp->src_ip;
                arp->dst_mac = arp->src_mac;
                arp->src_ip  = backend_->GetIpAddress();
                arp->src_mac = backend_->GetMacAddress();
                return true;

            case 0x0200: // Reply
                InsertCache(arp->src_ip, arp->src_mac);
                break;

            default:
                break;
        }
    }

    return false;
}

void AddressResolutionProtocol::RequestMacAddress(uint32_t ip_be) {
    AddressResolutionProtocolMessage arp;
    arp.hardware_type         = 0x0100;
    arp.protocol              = 0x0008;
    arp.hardware_address_size = 6;
    arp.protocol_address_size = 4;
    arp.command               = 0x0100;
    arp.src_mac               = backend_->GetMacAddress();
    arp.src_ip                = backend_->GetIpAddress();
    arp.dst_mac               = 0xFFFFFFFFFFFFULL;
    arp.dst_ip                = ip_be;

    Send(arp.dst_mac, reinterpret_cast<uint8_t*>(&arp), sizeof(arp));
}

void AddressResolutionProtocol::BroadcastMacAddress(uint32_t ip_be) {
    AddressResolutionProtocolMessage arp;
    arp.hardware_type         = 0x0100;
    arp.protocol              = 0x0008;
    arp.hardware_address_size = 6;
    arp.protocol_address_size = 4;
    arp.command               = 0x0200;
    arp.src_mac               = backend_->GetMacAddress();
    arp.src_ip                = backend_->GetIpAddress();
    arp.dst_mac               = Resolve(ip_be);
    arp.dst_ip                = ip_be;

    Send(arp.dst_mac, reinterpret_cast<uint8_t*>(&arp), sizeof(arp));
}

uint64_t AddressResolutionProtocol::GetMacFromCache(uint32_t ip_be) const {
    for (size_t i = 0; i < num_cache_entries_; ++i) {
        if (ip_cache_[i] == ip_be) {
            return mac_cache_[i];
        }
    }
    return 0xFFFFFFFFFFFFULL;
}

uint64_t AddressResolutionProtocol::Resolve(uint32_t ip_be, uint32_t max_spin) {
    uint64_t result = GetMacFromCache(ip_be);
    if (result == 0xFFFFFFFFFFFFULL) {
        RequestMacAddress(ip_be);
    }

    for (uint32_t i = 0; i < max_spin && result == 0xFFFFFFFFFFFFULL; ++i) {
        result = GetMacFromCache(ip_be);
    }
    return result;
}

} // namespace networking
} // namespace triton
