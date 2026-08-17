#pragma once

#include <QObject>
#include <QThread>
#include <QMap>
#include <QString>
#include <atomic>

// Windows raw socket includes
#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <iphlpapi.h>
  #include <windows.h>
#endif

struct ProcessTraffic {
    QString  processName;
    quint64  rxBytes = 0;
    quint64  txBytes = 0;
    quint64  rxSpeed = 0;  // bytes/sec
    quint64  txSpeed = 0;
    quint32  packets = 0;
};

class NetworkMonitor : public QObject
{
    Q_OBJECT

public:
    explicit NetworkMonitor(QObject *parent = nullptr);
    ~NetworkMonitor();

    void start();
    void stop();

signals:
    // Emitted every ~1 second with aggregated per-process stats
    void trafficUpdated(const QString &process, quint64 rxBps, quint64 txBps);

private:
    void captureLoop();
    bool openRawSocket();
    void processPacket(const uint8_t *buf, int len, bool isInbound);
    QString pidToProcessName(uint32_t pid);
    uint32_t findPidForConnection(uint16_t srcPort, uint16_t dstPort, uint8_t proto);
    void pickBestAdapter();

#ifdef _WIN32
    SOCKET m_sock4 = INVALID_SOCKET;
    SOCKET m_sock6 = INVALID_SOCKET;
    struct in_addr m_localAddr {};
#endif

    QThread             *m_thread;
    std::atomic<bool>    m_running{false};
    QMap<QString, ProcessTraffic> m_traffic;
};
