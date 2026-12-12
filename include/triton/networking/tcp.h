#ifndef TRITON_NETWORKING_TCP_H
#define TRITON_NETWORKING_TCP_H

#include <triton/common/types.h>
#include <triton/networking/ipv4.h>

namespace triton {
namespace networking {

enum class TcpSocketState : uint8_t {
    Closed,
    Listen,
    SynSent,
    SynReceived,
    Established,
    FinWait1,
    FinWait2,
    Closing,
    TimeWait,
    CloseWait,
    LastAck
};

enum TcpFlag : uint8_t {
    TCP_FIN = 0x01,
    TCP_SYN = 0x02,
    TCP_RST = 0x04,
    TCP_PSH = 0x08,
    TCP_ACK = 0x10,
    TCP_URG = 0x20
};

struct TransmissionControlProtocolHeader {
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t sequence_number;
    uint32_t acknowledgement_number;

    uint8_t  reserved : 4;
    uint8_t  header_size_32 : 4;
    uint8_t  flags;

    uint16_t window_size;
    uint16_t checksum;
    uint16_t urgent_ptr;
} __attribute__((packed));

struct TransmissionControlProtocolPseudoHeader {
    uint32_t src_ip;
    uint32_t dst_ip;
    uint8_t  zero;
    uint8_t  protocol;
    uint16_t total_length;
} __attribute__((packed));

static_assert(sizeof(TransmissionControlProtocolHeader) == 20, "TCP header must be 20 bytes");
static_assert(sizeof(TransmissionControlProtocolPseudoHeader) == 12, "TCP pseudo-header must be 12 bytes");

class TransmissionControlProtocolSocket;
class TransmissionControlProtocolProvider;

class TransmissionControlProtocolHandler {
public:
    TransmissionControlProtocolHandler();
    virtual ~TransmissionControlProtocolHandler();
    virtual bool HandleTransmissionControlProtocolMessage(
        TransmissionControlProtocolSocket* socket, uint8_t* data, uint16_t size);
};

class TransmissionControlProtocolSocket {
    friend class TransmissionControlProtocolProvider;

public:
    explicit TransmissionControlProtocolSocket(TransmissionControlProtocolProvider* backend);
    virtual ~TransmissionControlProtocolSocket();

    virtual bool HandleTransmissionControlProtocolMessage(uint8_t* data, uint16_t size);
    virtual void Send(uint8_t* data, uint16_t size);
    virtual void Disconnect();

    TcpSocketState State() const { return state_; }

protected:
    uint16_t remote_port_;
    uint32_t remote_ip_;
    uint16_t local_port_;
    uint32_t local_ip_;
    uint32_t sequence_number_;
    uint32_t acknowledgement_number_;
    TransmissionControlProtocolProvider* backend_;
    TransmissionControlProtocolHandler* handler_;
    TcpSocketState state_;
};

class TransmissionControlProtocolProvider : public InternetProtocolHandler {
public:
    static constexpr size_t MAX_SOCKETS = 256;

    explicit TransmissionControlProtocolProvider(InternetProtocolProvider* backend);
    ~TransmissionControlProtocolProvider() override;

    bool OnInternetProtocolReceived(uint32_t src_ip_be, uint32_t dst_ip_be,
                                    uint8_t* payload, uint32_t size) override;

    TransmissionControlProtocolSocket* Connect(uint32_t ip, uint16_t port);
    TransmissionControlProtocolSocket* Listen(uint16_t port);
    void Disconnect(TransmissionControlProtocolSocket* socket);
    void Send(TransmissionControlProtocolSocket* socket, uint8_t* data, uint16_t size,
              uint16_t flags = 0);
    void Bind(TransmissionControlProtocolSocket* socket,
              TransmissionControlProtocolHandler* handler);

private:
    TransmissionControlProtocolSocket* sockets_[MAX_SOCKETS];
    size_t num_sockets_;
    uint16_t free_port_;
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_TCP_H
