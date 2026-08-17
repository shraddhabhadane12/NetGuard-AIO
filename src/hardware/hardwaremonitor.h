#pragma once

#include <QObject>
#include <QThread>
#include <atomic>

struct HardwareSnapshot {
    double cpuLoad   = 0.0;   // 0-100 %
    double ramUsedGB = 0.0;
    double ramTotalGB= 0.0;
    double gpuLoad   = 0.0;   // 0-100 %
    double cpuTempC  = 0.0;   // Celsius
    double gpuTempC  = 0.0;
    QString gpuName;
};

class HardwareMonitor : public QObject
{
    Q_OBJECT

public:
    explicit HardwareMonitor(QObject *parent = nullptr);
    ~HardwareMonitor();

    void start();
    void stop();

signals:
    void hardwareUpdated(double cpu, double ram, double gpu, double temp);
    void snapshotReady(HardwareSnapshot snapshot);

private:
    void monitorLoop();
    double queryCpuLoad();
    double queryGpuLoad();
    double queryCpuTemp();
    void   queryRam(double &usedGB, double &totalGB);

    QThread          *m_thread;
    std::atomic<bool> m_running{false};

#ifdef _WIN32
    void *m_pdhQuery    = nullptr;  // PDH_HQUERY
    void *m_cpuCounter  = nullptr;  // PDH_HCOUNTER
    bool  m_pdhInit     = false;
#endif
};
