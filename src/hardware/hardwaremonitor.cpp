#include "hardwaremonitor.h"
#include <QThread>
#include <QDebug>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <pdh.h>
  #pragma comment(lib, "pdh.lib")
#endif

HardwareMonitor::HardwareMonitor(QObject *parent)
    : QObject(parent)
    , m_thread(new QThread(this))
{
}

HardwareMonitor::~HardwareMonitor()
{
    stop();
}

void HardwareMonitor::start()
{
    if (m_running) return;
    m_running = true;

    QThread *t = new QThread(this);
    connect(t, &QThread::started, this, &HardwareMonitor::monitorLoop);
    connect(t, &QThread::finished, t, &QThread::deleteLater);
    this->moveToThread(t);
    t->start();
}

void HardwareMonitor::stop()
{
    m_running = false;
#ifdef _WIN32
    if (m_pdhQuery) {
        PdhCloseQuery(reinterpret_cast<PDH_HQUERY>(m_pdhQuery));
        m_pdhQuery = nullptr;
    }
#endif
}

void HardwareMonitor::monitorLoop()
{
#ifdef _WIN32
    // Init PDH for CPU
    PDH_HQUERY query = nullptr;
    PDH_HCOUNTER cpuCtr = nullptr;
    if (PdhOpenQuery(nullptr, 0, &query) == ERROR_SUCCESS) {
        PdhAddEnglishCounterW(query,
            L"\\Processor(_Total)\\% Processor Time",
            0, &cpuCtr);
        PdhCollectQueryData(query);  // First call primes the counter
        m_pdhQuery   = query;
        m_cpuCounter = cpuCtr;
        m_pdhInit    = true;
    }
#endif

    while (m_running) {
        QThread::sleep(1);  // 1-second sampling interval

        HardwareSnapshot snap;
        snap.cpuLoad = queryCpuLoad();
        snap.gpuLoad = queryGpuLoad();
        snap.cpuTempC = queryCpuTemp();
        queryRam(snap.ramUsedGB, snap.ramTotalGB);

        emit snapshotReady(snap);
        emit hardwareUpdated(snap.cpuLoad, snap.ramUsedGB, snap.gpuLoad, snap.cpuTempC);
    }
}

double HardwareMonitor::queryCpuLoad()
{
#ifdef _WIN32
    if (!m_pdhInit || !m_cpuCounter) return 0.0;

    PDH_HQUERY   query = reinterpret_cast<PDH_HQUERY>(m_pdhQuery);
    PDH_HCOUNTER ctr   = reinterpret_cast<PDH_HCOUNTER>(m_cpuCounter);

    PdhCollectQueryData(query);

    PDH_FMT_COUNTERVALUE val{};
    if (PdhGetFormattedCounterValue(ctr, PDH_FMT_DOUBLE, nullptr, &val) == ERROR_SUCCESS)
        return val.doubleValue;
#endif
    return 0.0;
}

double HardwareMonitor::queryGpuLoad()
{
    // GPU load via WMI Win32_PerfFormattedData_GPUPerformanceCounters_GPUEngine
    // Simplified stub — full WMI implementation requires COM/IWbemServices setup
    // See networkmonitor.cpp for the WMI pattern to replicate here
    return 0.0;
}

double HardwareMonitor::queryCpuTemp()
{
    // CPU temp via WMI MSAcpi_ThermalZoneTemperature (ROOT\WMI)
    // Returns Kelvin * 10, convert: (val / 10.0) - 273.15
    // Stub — requires IWbemServices query
    return 0.0;
}

void HardwareMonitor::queryRam(double &usedGB, double &totalGB)
{
#ifdef _WIN32
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        totalGB = mem.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        usedGB  = (mem.ullTotalPhys - mem.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0);
        return;
    }
#endif
    usedGB = totalGB = 0.0;
}
