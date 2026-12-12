# Networking Stack Architecture

TRITON implements a layered networking stack backed by the **AMD Am79C973 (PCnet-FAST III)** PCI Ethernet NIC driver, which is directly supported by QEMU via `-netdev user,id=net0 -device pcnet,netdev=net0`.

```mermaid
flowchart BT
    NIC["AmdAm79c973 (PCI PCnet-FAST III, 8x TX/RX Descriptor Rings)"] --> ETH["EtherFrameProvider (Ethernet II Framing & EtherType Dispatch)"]
    ETH -->|0x0806| ARP["AddressResolutionProtocol (128-entry IP->MAC Cache)"]
    ETH -->|0x0800| IP["InternetProtocolProvider (IPv4, RFC 1071 Checksum, Gateway Routing)"]
    IP -->|0x01| ICMP["InternetControlMessageProtocol (Echo Request/Reply)"]
    IP -->|0x11| UDP["UserDatagramProtocolProvider (Datagram Sockets)"]
    IP -->|0x06| TCP["TransmissionControlProtocolProvider (State Machine, Pseudo-Header Checksum)"]
    TCP --> HTTP["HttpClient (HTTP/1.0 GET Builder & Response Parser)"]
```

## Protocol Scope & Documented Limitations

- **Ethernet II**: Supports unicast and broadcast frames up to 1500-byte MTU; VLAN tagging (802.1Q) is not implemented.
- **ARP**: 128-entry static cache without TTL expiration; blocking spin-wait resolution (`max_spin` bounded).
- **IPv4**: Validates version, IHL, and RFC 1071 header checksum; supports subnet mask + default gateway routing. IP fragmentation/reassembly is not implemented.
- **ICMP**: Handles Echo Request (type 8) and Echo Reply (type 0).
- **UDP**: Supports listening and connected sockets; IPv4 UDP checksum is set to `0` (optional per RFC 768).
- **TCP**: Implements core state machine (`LISTEN`, `SYN_SENT`, `SYN_RECEIVED`, `ESTABLISHED`, `FIN_WAIT1`, `FIN_WAIT2`, `CLOSE_WAIT`, `CLOSED`), 3-way handshake, pseudo-header checksum, in-order payload delivery, and FIN/RST teardown. Congestion control, sliding-window SACK, and timer-based retransmission queues are not yet implemented.
- **HTTP**: Supports basic HTTP/1.0 `GET` request generation and status-code/header-body parsing; chunked transfer encoding and TLS/HTTPS are not supported.
