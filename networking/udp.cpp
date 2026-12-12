#include <triton/networking/udp.h>
#include <triton/memory/heap.h>
#include <triton/common/string.h>

namespace triton {
namespace networking {

UserDatagramProtocolHandler::UserDatagramProtocolHandler() {}
UserDatagramProtocolHandler::~UserDatagramProtocolHandler() {}
void UserDatagramProtocolHandler::HandleUserDatagramProtocolMessage(
    UserDatagramProtocolSocket*, uint8_t*, uint16_t) {}

UserDatagramProtocolSocket::UserDatagramProtocolSocket(UserDatagramProtocolProvider* backend)
    : remote_port_(0),
      remote_ip_(0),
      local_port_(0),
      local_ip_(0),
      backend_(backend),
      handler_(nullptr),
      listening_(false)
{}

UserDatagramProtocolSocket::~UserDatagramProtocolSocket() {}

void UserDatagramProtocolSocket::HandleUserDatagramProtocolMessage(uint8_t* data, uint16_t size) {
    if (handler_) {
        handler_->HandleUserDatagramProtocolMessage(this, data, size);
    }
}

void UserDatagramProtocolSocket::Send(uint8_t* data, uint16_t size) {
    if (backend_) {
        backend_->Send(this, data, size);
    }
}

void UserDatagramProtocolSocket::Disconnect() {
    if (backend_) {
        backend_->Disconnect(this);
    }
}

UserDatagramProtocolProvider::UserDatagramProtocolProvider(InternetProtocolProvider* backend)
    : InternetProtocolHandler(backend, 0x11),
      num_sockets_(0),
      free_port_(1024)
{
    for (size_t i = 0; i < MAX_SOCKETS; ++i) {
        sockets_[i] = nullptr;
    }
}

UserDatagramProtocolProvider::~UserDatagramProtocolProvider() {}

bool UserDatagramProtocolProvider::OnInternetProtocolReceived(
    uint32_t src_ip_be, uint32_t dst_ip_be, uint8_t* payload, uint32_t size)
{
    if (!payload || size < sizeof(UserDatagramProtocolHeader)) {
        return false;
    }

    UserDatagramProtocolHeader* hdr = reinterpret_cast<UserDatagramProtocolHeader*>(payload);
    uint16_t local_port  = hdr->dst_port;
    uint16_t remote_port = hdr->src_port;
    uint16_t udp_len     = Swap16(hdr->length);
    if (udp_len < sizeof(UserDatagramProtocolHeader) || udp_len > size) {
        return false;
    }

    UserDatagramProtocolSocket* socket = nullptr;
    for (size_t i = 0; i < num_sockets_ && socket == nullptr; ++i) {
        if (sockets_[i]->local_port_ == local_port &&
            sockets_[i]->local_ip_ == dst_ip_be &&
            sockets_[i]->listening_) {
            socket = sockets_[i];
            socket->listening_   = false;
            socket->remote_port_ = remote_port;
            socket->remote_ip_   = src_ip_be;
        } else if (sockets_[i]->local_port_ == local_port &&
                   sockets_[i]->local_ip_ == dst_ip_be &&
                   sockets_[i]->remote_port_ == remote_port &&
                   sockets_[i]->remote_ip_ == src_ip_be) {
            socket = sockets_[i];
        }
    }

    if (socket != nullptr) {
        socket->HandleUserDatagramProtocolMessage(
            payload + sizeof(UserDatagramProtocolHeader),
            static_cast<uint16_t>(udp_len - sizeof(UserDatagramProtocolHeader)));
    }

    return false;
}

UserDatagramProtocolSocket* UserDatagramProtocolProvider::Connect(uint32_t ip, uint16_t port) {
    if (num_sockets_ >= MAX_SOCKETS) return nullptr;
    UserDatagramProtocolSocket* socket = new UserDatagramProtocolSocket(this);
    if (!socket) return nullptr;

    socket->remote_port_ = Swap16(port);
    socket->remote_ip_   = ip;
    socket->local_port_  = Swap16(free_port_++);
    socket->local_ip_    = backend_->GetIpAddress();
    sockets_[num_sockets_++] = socket;
    return socket;
}

UserDatagramProtocolSocket* UserDatagramProtocolProvider::Listen(uint16_t port) {
    if (num_sockets_ >= MAX_SOCKETS) return nullptr;
    UserDatagramProtocolSocket* socket = new UserDatagramProtocolSocket(this);
    if (!socket) return nullptr;

    socket->listening_  = true;
    socket->local_port_ = Swap16(port);
    socket->local_ip_   = backend_->GetIpAddress();
    sockets_[num_sockets_++] = socket;
    return socket;
}

void UserDatagramProtocolProvider::Disconnect(UserDatagramProtocolSocket* socket) {
    for (size_t i = 0; i < num_sockets_; ++i) {
        if (sockets_[i] == socket) {
            sockets_[i] = sockets_[--num_sockets_];
            delete socket;
            break;
        }
    }
}

void UserDatagramProtocolProvider::Send(UserDatagramProtocolSocket* socket,
                                        uint8_t* data, uint16_t size)
{
    if (!socket || !data || size > 1472) return;

    uint16_t total_len = static_cast<uint16_t>(size + sizeof(UserDatagramProtocolHeader));
    uint8_t* buffer = static_cast<uint8_t*>(memory::kmalloc(total_len));
    if (!buffer) return;

    UserDatagramProtocolHeader* hdr = reinterpret_cast<UserDatagramProtocolHeader*>(buffer);
    hdr->src_port = socket->local_port_;
    hdr->dst_port = socket->remote_port_;
    hdr->length   = Swap16(total_len);
    hdr->checksum = 0; // Optional in IPv4 UDP

    memcpy(buffer + sizeof(UserDatagramProtocolHeader), data, size);
    InternetProtocolHandler::Send(socket->remote_ip_, buffer, total_len);
    memory::kfree(buffer);
}

void UserDatagramProtocolProvider::Bind(UserDatagramProtocolSocket* socket,
                                        UserDatagramProtocolHandler* handler)
{
    if (socket) {
        socket->handler_ = handler;
    }
}

} // namespace networking
} // namespace triton
