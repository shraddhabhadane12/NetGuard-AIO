#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QSystemTrayIcon>
#include <QLabel>
#include "../network/networkmonitor.h"
#include "../firewall/firewallmanager.h"
#include "../hardware/hardwaremonitor.h"
#include "../taskbar/taskbaroverlay.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onTrafficUpdate(const QString &process, quint64 rxBytes, quint64 txBytes);
    void onHardwareUpdate(double cpu, double ram, double gpu, double temp);
    void onTrayActivated(QSystemTrayIcon::ActivationReason reason);
    void toggleTheme();

private:
    void setupTray();
    void setupStatusBar();
    void applyDarkTheme();
    void applyLightTheme();

    Ui::MainWindow       *ui;
    NetworkMonitor       *m_netMonitor;
    FirewallManager      *m_fwManager;
    HardwareMonitor      *m_hwMonitor;
    TaskbarOverlay       *m_overlay;
    QSystemTrayIcon      *m_tray;
    QLabel               *m_statusSpeed;
    bool                  m_darkTheme = true;
};
