#pragma once
#include <cstdint>

// Wire-format IPv4 header (20 bytes minimum)
#pragma pack(push, 1)
struct IPv4Header {
    uint8_t  ihl_ver;    // version (4 bits) + IHL (4 bits)
    uint8_t  tos;
    uint16_t total_len;
    uint16_t id;
    uint16_t flags_frag;
    uint8_t  ttl;
    uint8_t  protocol;
    uint16_t checksum;
    uint32_t src_addr;
    uint32_t dst_addr;
};

// TCP header (20 bytes minimum)
struct TCPHeader {
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t seq;
    uint32_t ack;
    uint8_t  data_offset; // 4 bits data offset, 4 bits reserved
    uint8_t  flags;
    uint16_t window;
    uint16_t checksum;
    uint16_t urgent;
};

// UDP header (8 bytes)
struct UDPHeader {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t length;
    uint16_t checksum;
};

// ICMP header (8 bytes)
struct ICMPHeader {
    uint8_t  type;
    uint8_t  code;
    uint16_t checksum;
    uint16_t id;
    uint16_t sequence;
};
#pragma pack(pop)

// Protocol constants
#define PROTO_ICMP   1
#define PROTO_TCP    6
#define PROTO_UDP   17
#define PROTO_ICMPv6 58

class PacketParser {
public:
    // Returns human-readable protocol name from port number
    static const char* resolveService(uint16_t port);

    // Returns protocol name from IP protocol number
    static const char* protocolName(uint8_t proto);
};
