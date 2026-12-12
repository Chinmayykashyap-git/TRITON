#include <triton/networking/http.h>
#include <triton/common/string.h>

namespace triton {
namespace networking {

namespace {
bool AppendStr(char* dst, size_t& pos, size_t max_len, const char* src) {
    if (!src) return false;
    while (*src) {
        if (pos + 1 >= max_len) return false;
        dst[pos++] = *src++;
    }
    dst[pos] = '\0';
    return true;
}
} // namespace

size_t HttpClient::BuildGetRequest(char* out_buf, size_t max_len,
                                   const char* host, const char* path)
{
    if (!out_buf || max_len < 32 || !host || !path) return 0;
    size_t pos = 0;
    out_buf[0] = '\0';

    if (!AppendStr(out_buf, pos, max_len, "GET ")) return 0;
    if (!AppendStr(out_buf, pos, max_len, path)) return 0;
    if (!AppendStr(out_buf, pos, max_len, " HTTP/1.0\r\nHost: ")) return 0;
    if (!AppendStr(out_buf, pos, max_len, host)) return 0;
    if (!AppendStr(out_buf, pos, max_len, "\r\nUser-Agent: TRITON-OS/1.0\r\nConnection: close\r\n\r\n")) {
        return 0;
    }
    return pos;
}

HttpResponse HttpClient::ParseResponse(const char* raw, size_t len) {
    HttpResponse resp = { 0, nullptr, 0, false };
    if (!raw || len < 12) return resp;

    // Must begin with "HTTP/1."
    if (strncmp(raw, "HTTP/1.", 7) != 0) return resp;

    // Locate first space before 3-digit status code
    size_t i = 7;
    while (i < len && raw[i] != ' ') ++i;
    while (i < len && raw[i] == ' ') ++i;
    if (i + 3 > len) return resp;

    uint16_t code = 0;
    for (size_t d = 0; d < 3; ++d) {
        char c = raw[i + d];
        if (c < '0' || c > '9') return resp;
        code = static_cast<uint16_t>(code * 10 + (c - '0'));
    }
    resp.status_code = code;

    // Locate header/body separator "\r\n\r\n"
    for (size_t pos = i; pos + 3 < len; ++pos) {
        if (raw[pos] == '\r' && raw[pos + 1] == '\n' &&
            raw[pos + 2] == '\r' && raw[pos + 3] == '\n') {
            resp.body        = raw + pos + 4;
            resp.body_length = len - (pos + 4);
            resp.valid       = true;
            return resp;
        }
    }

    return resp;
}

bool HttpClient::SendGet(TransmissionControlProtocolSocket* socket,
                         const char* host, const char* path)
{
    if (!socket || socket->State() != TcpSocketState::Established) {
        return false;
    }
    char req[512];
    size_t len = BuildGetRequest(req, sizeof(req), host, path);
    if (len == 0) return false;

    socket->Send(reinterpret_cast<uint8_t*>(req), static_cast<uint16_t>(len));
    return true;
}

} // namespace networking
} // namespace triton
