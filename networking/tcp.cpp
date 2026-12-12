#include <triton/networking/tcp.h>
#include <triton/memory/heap.h>
#include <triton/common/string.h>

namespace triton {
namespace networking {

TransmissionControlProtocolHandler::TransmissionControlProtocolHandler() {}
TransmissionControlProtocolHandler::~TransmissionControlProtocolHandler() {}
bool TransmissionControlProtocolHandler::HandleTransmissionControlProtocolMessage(
    TransmissionControlProtocolSocket*, uint8_t*, uint16_t) { return true; }

TransmissionControlProtocolSocket::TransmissionControlProtocolSocket(
    TransmissionControlProtocolProvider* backend)
    : remote_port_(0),
      remote_ip_(0),
      local_port_(0),
      local_ip_(0),
      sequence_number_(0),
      acknowledgement_number_(0),
      backend_(backend),
      handler_(nullptr),
      state_(TcpSocketState::Closed)
{}

TransmissionControlProtocolSocket::~TransmissionControlProtocolSocket() {}

bool TransmissionControlProtocolSocket::HandleTransmissionControlProtocolMessage(
    uint8_t* data, uint16_t size)
{
    if (handler_) {
        return handler_->HandleTransmissionControlProtocolMessage(this, data, size);
    }
    return false;
}

void TransmissionControlProtocolSocket::Send(uint8_t* data, uint16_t size) {
    if (backend_) {
        backend_->Send(this, data, size, TCP_PSH | TCP_ACK);
    }
}

void TransmissionControlProtocolSocket::Disconnect() {
    if (backend_) {
        backend_->Disconnect(this);
    }
}

TransmissionControlProtocolProvider::TransmissionControlProtocolProvider(
    InternetProtocolProvider* backend)
    : InternetProtocolHandler(backend, 0x06),
      num_sockets_(0),
      free_port_(1024)
{
    for (size_t i = 0; i < MAX_SOCKETS; ++i) {
        sockets_[i] = nullptr;
    }
}

TransmissionControlProtocolProvider::~TransmissionControlProtocolProvider() {}

bool TransmissionControlProtocolProvider::OnInternetProtocolReceived(
    uint32_t src_ip_be, uint32_t dst_ip_be, uint8_t* payload, uint32_t size)
{
    if (!payload || size < sizeof(TransmissionControlProtocolHeader)) {
        return false;
    }

    TransmissionControlProtocolHeader* msg =
        reinterpret_cast<TransmissionControlProtocolHeader*>(payload);

    uint16_t local_port  = msg->dst_port;
    uint16_t remote_port = msg->src_port;
    uint32_t header_bytes = static_cast<uint32_t>(msg->header_size_32) * 4;
    if (header_bytes < sizeof(TransmissionControlProtocolHeader) || header_bytes > size) {
        return false;
    }

    TransmissionControlProtocolSocket* socket = nullptr;
    for (size_t i = 0; i < num_sockets_ && socket == nullptr; ++i) {
        if (sockets_[i]->local_port_ == local_port &&
            sockets_[i]->local_ip_ == dst_ip_be &&
            sockets_[i]->state_ == TcpSocketState::Listen &&
            (msg->flags & (TCP_SYN | TCP_ACK)) == TCP_SYN) {
            socket = sockets_[i];
        } else if (sockets_[i]->local_port_ == local_port &&
                   sockets_[i]->local_ip_ == dst_ip_be &&
                   sockets_[i]->remote_port_ == remote_port &&
                   sockets_[i]->remote_ip_ == src_ip_be) {
            socket = sockets_[i];
        }
    }

    if (socket == nullptr) {
        return false;
    }

    bool reset = false;
    if (msg->flags & TCP_RST) {
        socket->state_ = TcpSocketState::Closed;
    }

    if (socket->state_ != TcpSocketState::Closed) {
        switch (msg->flags & (TCP_SYN | TCP_ACK | TCP_FIN)) {
            case TCP_SYN:
                if (socket->state_ == TcpSocketState::Listen) {
                    socket->state_ = TcpSocketState::SynReceived;
                    socket->remote_port_ = remote_port;
                    socket->remote_ip_   = src_ip_be;
                    socket->acknowledgement_number_ = Swap32(msg->sequence_number) + 1;
                    socket->sequence_number_ = 0xBEEFCAFEU;
                    Send(socket, nullptr, 0, TCP_SYN | TCP_ACK);
                    socket->sequence_number_++;
                } else {
                    reset = true;
                }
                break;

            case TCP_SYN | TCP_ACK:
                if (socket->state_ == TcpSocketState::SynSent) {
                    socket->state_ = TcpSocketState::Established;
                    socket->acknowledgement_number_ = Swap32(msg->sequence_number) + 1;
                    socket->sequence_number_++;
                    Send(socket, nullptr, 0, TCP_ACK);
                } else {
                    reset = true;
                }
                break;

            case TCP_SYN | TCP_FIN:
            case TCP_SYN | TCP_FIN | TCP_ACK:
                reset = true;
                break;

            case TCP_FIN:
            case TCP_FIN | TCP_ACK:
                if (socket->state_ == TcpSocketState::Established) {
                    socket->state_ = TcpSocketState::CloseWait;
                    socket->acknowledgement_number_++;
                    Send(socket, nullptr, 0, TCP_ACK);
                    Send(socket, nullptr, 0, TCP_FIN | TCP_ACK);
                } else if (socket->state_ == TcpSocketState::CloseWait) {
                    socket->state_ = TcpSocketState::Closed;
                } else if (socket->state_ == TcpSocketState::FinWait1 ||
                           socket->state_ == TcpSocketState::FinWait2) {
                    socket->state_ = TcpSocketState::Closed;
                    socket->acknowledgement_number_++;
                    Send(socket, nullptr, 0, TCP_ACK);
                } else {
                    reset = true;
                }
                break;

            case TCP_ACK:
                if (socket->state_ == TcpSocketState::SynReceived) {
                    socket->state_ = TcpSocketState::Established;
                    return false;
                } else if (socket->state_ == TcpSocketState::FinWait1) {
                    socket->state_ = TcpSocketState::FinWait2;
                    return false;
                } else if (socket->state_ == TcpSocketState::CloseWait) {
                    socket->state_ = TcpSocketState::Closed;
                    break;
                }
                // Fall through to handle payload data with ACK
                [[fallthrough]];

            default:
                if (Swap32(msg->sequence_number) == socket->acknowledgement_number_) {
                    uint32_t data_len = size - header_bytes;
                    if (data_len > 0) {
                        reset = !socket->HandleTransmissionControlProtocolMessage(
                            payload + header_bytes, static_cast<uint16_t>(data_len));
                        if (!reset) {
                            socket->acknowledgement_number_ += data_len;
                            Send(socket, nullptr, 0, TCP_ACK);
                        }
                    }
                } else {
                    reset = true;
                }
                break;
        }
    }

    if (reset) {
        Send(socket, nullptr, 0, TCP_RST);
        socket->state_ = TcpSocketState::Closed;
    }

    if (socket->state_ == TcpSocketState::Closed) {
        for (size_t i = 0; i < num_sockets_; ++i) {
            if (sockets_[i] == socket) {
                sockets_[i] = sockets_[--num_sockets_];
                delete socket;
                break;
            }
        }
    }

    return false;
}

void TransmissionControlProtocolProvider::Send(TransmissionControlProtocolSocket* socket,
                                               uint8_t* data, uint16_t size, uint16_t flags)
{
    if (!socket) return;

    uint16_t tcp_len = static_cast<uint16_t>(sizeof(TransmissionControlProtocolHeader) + size);
    uint16_t alloc_len = static_cast<uint16_t>(
        sizeof(TransmissionControlProtocolPseudoHeader) + tcp_len);

    uint8_t* buffer = static_cast<uint8_t*>(memory::kmalloc(alloc_len));
    if (!buffer) return;

    TransmissionControlProtocolPseudoHeader* phdr =
        reinterpret_cast<TransmissionControlProtocolPseudoHeader*>(buffer);
    TransmissionControlProtocolHeader* msg =
        reinterpret_cast<TransmissionControlProtocolHeader*>(
            buffer + sizeof(TransmissionControlProtocolPseudoHeader));

    msg->header_size_32         = sizeof(TransmissionControlProtocolHeader) / 4;
    msg->reserved               = 0;
    msg->src_port               = socket->local_port_;
    msg->dst_port               = socket->remote_port_;
    msg->acknowledgement_number = Swap32(socket->acknowledgement_number_);
    msg->sequence_number        = Swap32(socket->sequence_number_);
    msg->flags                  = static_cast<uint8_t>(flags);
    msg->window_size            = Swap16(0xFFFF);
    msg->urgent_ptr             = 0;
    msg->checksum               = 0;

    if (data && size > 0) {
        memcpy(buffer + sizeof(TransmissionControlProtocolPseudoHeader) +
                   sizeof(TransmissionControlProtocolHeader),
               data, size);
    }

    phdr->src_ip       = socket->local_ip_;
    phdr->dst_ip       = socket->remote_ip_;
    phdr->zero         = 0;
    phdr->protocol     = 0x06;
    phdr->total_length = Swap16(tcp_len);

    msg->checksum = InternetProtocolProvider::Checksum(
        reinterpret_cast<uint16_t*>(buffer), alloc_len);

    socket->sequence_number_ += size;

    InternetProtocolHandler::Send(
        socket->remote_ip_,
        reinterpret_cast<uint8_t*>(msg),
        tcp_len);

    memory::kfree(buffer);
}

TransmissionControlProtocolSocket* TransmissionControlProtocolProvider::Connect(
    uint32_t ip, uint16_t port)
{
    if (num_sockets_ >= MAX_SOCKETS) return nullptr;
    TransmissionControlProtocolSocket* socket = new TransmissionControlProtocolSocket(this);
    if (!socket) return nullptr;

    socket->remote_port_     = Swap16(port);
    socket->remote_ip_       = ip;
    socket->local_port_      = Swap16(free_port_++);
    socket->local_ip_        = backend_->GetIpAddress();
    socket->sequence_number_ = 0xBEEFCAFEU;
    socket->state_           = TcpSocketState::SynSent;

    sockets_[num_sockets_++] = socket;
    Send(socket, nullptr, 0, TCP_SYN);
    return socket;
}

TransmissionControlProtocolSocket* TransmissionControlProtocolProvider::Listen(uint16_t port) {
    if (num_sockets_ >= MAX_SOCKETS) return nullptr;
    TransmissionControlProtocolSocket* socket = new TransmissionControlProtocolSocket(this);
    if (!socket) return nullptr;

    socket->state_      = TcpSocketState::Listen;
    socket->local_port_ = Swap16(port);
    socket->local_ip_   = backend_->GetIpAddress();
    sockets_[num_sockets_++] = socket;
    return socket;
}

void TransmissionControlProtocolProvider::Disconnect(TransmissionControlProtocolSocket* socket) {
    if (!socket) return;
    socket->state_ = TcpSocketState::FinWait1;
    Send(socket, nullptr, 0, TCP_FIN | TCP_ACK);
    socket->sequence_number_++;
}

void TransmissionControlProtocolProvider::Bind(TransmissionControlProtocolSocket* socket,
                                               TransmissionControlProtocolHandler* handler)
{
    if (socket) {
        socket->handler_ = handler;
    }
}

} // namespace networking
} // namespace triton
