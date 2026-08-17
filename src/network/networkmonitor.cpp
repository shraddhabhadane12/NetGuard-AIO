#include "networkmonitor.h"
#include "packetparser.h"
#include <QTimer>
#include <QDebug>

#ifdef _WIN32
  #include <mstcpip.h>
  #include <tlhelp32.h>
  #pragma comment(lib, "ws2_32.lib")
  #pragma comment(lib, "iphlpapi.lib")
#endif

NetworkMonitor::NetworkMonitor(QObject *parent)
    : QObject(parent)
    , m_thread(new QThread(this))
{
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2), &wsa);
#endif
}

NetworkMonitor::~NetworkMonitor()
{
    stop();
}

void NetworkMonitor::start()
{
    if (m_running) return;
    m_running = true;

    // Move capture to background thread
    QThread *t = new QThread(this);
    connect(t, &QThread::started, this, &NetworkMonitor::captureLoop);
    connect(t, &QThread::finished, t, &QThread::deleteLater);
    this->moveToThread(t);
    t->start();
}

void NetworkMonitor::stop()
{
    m_running = false;
#ifdef _WIN32
    if (m_sock4 != INVALID_SOCKET) { closesocket(m_sock4); m_sock4 = INVALID_SOCKET; }
    if (m_sock6 != INVALID_SOCKET) { closesocket(m_sock6); m_sock6 = INVALID_SOCKET; }
    WSACleanup();
#endif
}

void NetworkMonitor::captureLoop()
{
#ifdef _WIN32
    pickBestAdapter();
    if (!openRawSocket()) {
        qWarning() << "[NetworkMonitor] Failed to open raw socket. Run as Administrator.";
        return;
    }

    const int BUF_SIZE = 65536;
    std::vector<uint8_t> buf(BUF_SIZE);

    // Use select() for non-blocking read
    while (m_running) {
        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(m_sock4, &fds);

        timeval tv{0, 250000}; // 250ms timeout
        int ret = select(0, &fds, nullptr, nullptr, &tv);
        if (ret <= 0) continue;

        int n = recv(m_sock4, reinterpret_cast<char*>(buf.data()), BUF_SIZE, 0);
        if (n > 0) {
            processPacket(buf.data(), n, true);
        }
    }
#endif
}

bool NetworkMonitor::openRawSocket()
{
#ifdef _WIN32
    m_sock4 = WSASocket(AF_INET, SOCK_RAW, IPPROTO_IP, nullptr, 0, WSA_FLAG_OVERLAPPED);
    if (m_sock4 == INVALID_SOCKET) return false;

    // Bind to local adapter
    sockaddr_in sa{};
    sa.sin_family      = AF_INET;
    sa.sin_addr        = m_localAddr;
    if (bind(m_sock4, reinterpret_cast<sockaddr*>(&sa), sizeof(sa)) == SOCKET_ERROR)
        return false;

    // Enable promiscuous mode
    DWORD flag = 1, bytes = 0;
    WSAIoctl(m_sock4, SIO_RCVALL, &flag, sizeof(flag), nullptr, 0, &bytes, nullptr, nullptr);
    return true;
#else
    return false;
#endif
}

void NetworkMonitor::pickBestAdapter()
{
#ifdef _WIN32
    // Find which adapter handles default route
    DWORD bestIfIdx = 0;
    // Use 8.8.8.8 as target to find default gateway adapter
    DWORD dest = inet_addr("8.8.8.8");
    GetBestInterface(dest, &bestIfIdx);

    // Enumerate adapters to find matching IP
    ULONG bufLen = 15000;
    std::vector<BYTE> addrBuf(bufLen);
    auto* addrs = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(addrBuf.data());
    GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_DNS_SERVER, nullptr, addrs, &bufLen);

    for (auto* a = addrs; a; a = a->Next) {
        if (a->IfIndex != bestIfIdx) continue;
        // Skip virtual adapters
        QString desc = QString::fromWCharArray(a->Description).toLower();
        if (desc.contains("vmware") || desc.contains("virtualbox") ||
            desc.contains("hamachi") || desc.contains("tap") ||
            desc.contains("loopback") || desc.contains("wsl")) continue;

        // Get the first IPv4 address
        for (auto* ua = a->FirstUnicastAddress; ua; ua = ua->Next) {
            auto* sa4 = reinterpret_cast<sockaddr_in*>(ua->Address.lpSockaddr);
            if (sa4->sin_family == AF_INET) {
                m_localAddr = sa4->sin_addr;
                qDebug() << "[NetworkMonitor] Using adapter:" << QString::fromWCharArray(a->Description);
                return;
            }
        }
    }
#endif
}

void NetworkMonitor::processPacket(const uint8_t *buf, int len, bool isInbound)
{
    if (len < 20) return;

    auto *ip = reinterpret_cast<const IPv4Header*>(buf);
    uint8_t  ihl   = (ip->ihl_ver & 0x0F) * 4;
    uint8_t  proto = ip->protocol;
    uint16_t srcPort = 0, dstPort = 0;

    if (proto == PROTO_TCP && len >= ihl + 20) {
        auto *tcp = reinterpret_cast<const TCPHeader*>(buf + ihl);
        srcPort = ntohs(tcp->src_port);
        dstPort = ntohs(tcp->dst_port);
    } else if (proto == PROTO_UDP && len >= ihl + 8) {
        auto *udp = reinterpret_cast<const UDPHeader*>(buf + ihl);
        srcPort = ntohs(udp->src_port);
        dstPort = ntohs(udp->dst_port);
    }

    uint32_t pid = findPidForConnection(srcPort, dstPort, proto);
    QString procName = pidToProcessName(pid);
    if (procName.isEmpty()) procName = "Unknown";

    auto &entry = m_traffic[procName];
    entry.processName = procName;
    if (isInbound) entry.rxBytes += len;
    else           entry.txBytes += len;
    entry.packets++;

    // Emit batched update every ~50 packets
    if (entry.packets % 50 == 0) {
        emit trafficUpdated(procName, entry.rxBytes, entry.txBytes);
    }
}

uint32_t NetworkMonitor::findPidForConnection(uint16_t srcPort, uint16_t dstPort, uint8_t proto)
{
#ifdef _WIN32
    if (proto == PROTO_TCP) {
        DWORD tabSize = 0;
        GetExtendedTcpTable(nullptr, &tabSize, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0);
        std::vector<BYTE> tabBuf(tabSize);
        auto *tab = reinterpret_cast<MIB_TCPTABLE_OWNER_PID*>(tabBuf.data());
        if (GetExtendedTcpTable(tab, &tabSize, FALSE, AF_INET, TCP_TABLE_OWNER_PID_ALL, 0) == NO_ERROR) {
            for (DWORD i = 0; i < tab->dwNumEntries; ++i) {
                uint16_t lPort = ntohs(static_cast<uint16_t>(tab->table[i].dwLocalPort));
                uint16_t rPort = ntohs(static_cast<uint16_t>(tab->table[i].dwRemotePort));
                if (lPort == srcPort || lPort == dstPort || rPort == srcPort || rPort == dstPort)
                    return tab->table[i].dwOwningPid;
            }
        }
    } else if (proto == PROTO_UDP) {
        DWORD tabSize = 0;
        GetExtendedUdpTable(nullptr, &tabSize, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0);
        std::vector<BYTE> tabBuf(tabSize);
        auto *tab = reinterpret_cast<MIB_UDPTABLE_OWNER_PID*>(tabBuf.data());
        if (GetExtendedUdpTable(tab, &tabSize, FALSE, AF_INET, UDP_TABLE_OWNER_PID, 0) == NO_ERROR) {
            for (DWORD i = 0; i < tab->dwNumEntries; ++i) {
                uint16_t lPort = ntohs(static_cast<uint16_t>(tab->table[i].dwLocalPort));
                if (lPort == srcPort || lPort == dstPort)
                    return tab->table[i].dwOwningPid;
            }
        }
    }
#endif
    return 0;
}

QString NetworkMonitor::pidToProcessName(uint32_t pid)
{
    if (pid == 0) return {};
#ifdef _WIN32
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return {};

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pe.th32ProcessID == pid) {
                CloseHandle(snap);
                return QString::fromWCharArray(pe.szExeFile);
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
#endif
    return {};
}
