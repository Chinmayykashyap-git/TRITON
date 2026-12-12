#ifndef TRITON_NETWORKING_HTTP_H
#define TRITON_NETWORKING_HTTP_H

#include <triton/common/types.h>
#include <triton/networking/tcp.h>

namespace triton {
namespace networking {

struct HttpResponse {
    uint16_t status_code;
    const char* body;
    size_t body_length;
    bool valid;
};

class HttpClient {
public:
    static size_t BuildGetRequest(char* out_buf, size_t max_len,
                                  const char* host, const char* path);
    static HttpResponse ParseResponse(const char* raw, size_t len);
    static bool SendGet(TransmissionControlProtocolSocket* socket,
                        const char* host, const char* path);
};

} // namespace networking
} // namespace triton

#endif // TRITON_NETWORKING_HTTP_H
