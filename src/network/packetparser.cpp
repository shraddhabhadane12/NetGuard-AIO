#include "packetparser.h"

const char* PacketParser::resolveService(uint16_t port)
{
    switch (port) {
        case 80:    return "HTTP";
        case 443:   return "HTTPS";
        case 53:    return "DNS";
        case 22:    return "SSH";
        case 21:    return "FTP";
        case 25:    return "SMTP";
        case 587:   return "SMTP";
        case 143:   return "IMAP";
        case 993:   return "IMAPS";
        case 110:   return "POP3";
        case 3389:  return "RDP";
        case 3306:  return "MySQL";
        case 5432:  return "PostgreSQL";
        case 6379:  return "Redis";
        case 1433:  return "MSSQL";
        case 27017: return "MongoDB";
        case 8080:  return "HTTP-Alt";
        case 67: case 68: return "DHCP";
        case 123:   return "NTP";
        case 445:   return "SMB";
        case 137: case 138: case 139: return "NetBIOS";
        case 5060: case 5061: return "SIP";
        case 1194:  return "OpenVPN";
        case 51820: return "WireGuard";
        default:    return "Unknown";
    }
}

const char* PacketParser::protocolName(uint8_t proto)
{
    switch (proto) {
        case PROTO_TCP:   return "TCP";
        case PROTO_UDP:   return "UDP";
        case PROTO_ICMP:  return "ICMP";
        case PROTO_ICMPv6: return "ICMPv6";
        default:          return "Other";
    }
}
