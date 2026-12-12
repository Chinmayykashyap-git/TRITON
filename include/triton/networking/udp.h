#ifndef TRITON_NETWORKING_UDP_H
#define TRITON_NETWORKING_UDP_H

#include <triton/common/types.h>
#include <triton/networking/ipv4.h>

namespace triton {
namespace networking {

struct UserDatagramProtocolHeader {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t length;
    uint16_t checksum;
} __attribute__((packed));

static_assert(sizeof(UserDatagramProtocolHeader) == 8, "UDP header must be 8 bytes");

class UserDatagramProtocolSocket;
class UserDatagramProtocolProvider;

class UserDatagramProtocolHandler {
public:
    UserDatagramProtocolHandler();
    virtual ~UserDatagramProtocolHandler();
    virtual void HandleUserDatagramProtocolMessage(
        UserDatagramProtocolSocket* socket, uint8_t* data, uint16_t size);
};

class UserDatagramProtocolSocket {
    friend class UserDatagramProtocolProvider;

public:
    explicit UserDatagramProtocolSocket(UserDatagramProtocolProvider* backend);
    virtual ~UserDatagramProtocolSocket();

    virtual void HandleUserDatagramProtocolMessage(uint8_t* data, uint16_t size);
    virtual void Send(uint8_t* data, uint16_t size);
    virtual void Disconnect();

protected:
    uint16_t remote_port_;
    uint32_t remote_ip_;
    uint16_t local_port_;
    uint32_t local_ip_;
    UserDatagramProtocolProvider* backend_;
    UserDatagramProtocolHandler* handler_;
    bool listening_;
};

class UserDatagramProtocolProvider : public InternetProtocolHandler {
public:
    static constexpr size_t MAX_SOCKETS = 256;

    explicit UserDatagramProtocolProvider(InternetProtocolProvider* backend);
    ~UserDatagramProtocolProvider() override;

    bool OnInternetProtocolReceived(uint32_t src_ip_be, uint32_t dst_ip_be,
                                    uint8_t* payload, uint32_t size) override;

    UserDatagramProtocolSocket* Connect(uint32_t ip, uint16_t port);
    UserDatagramProtocolSocket* Listen(uint16_t port);
    void Disconnect(UserDatagramProtocolSocket* socket);
    void Send(UserDatagramProtocolSocket* socket, uint8_t* data, uint16_t size);
    void Bind(UserDatagramProtocolSocket* socket, UserDatagramProtocolHandler* handler);

private:
    UserDatagramProtocolSocket* sockets_[MAX_SOCKETS];
    size_t num_sockets_;
    uint16_t free_port_;
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_UDP_H
