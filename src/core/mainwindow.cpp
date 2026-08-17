#include "mainwindow.h"
#include "version.h"
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QStatusBar>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_netMonitor(new NetworkMonitor(this))
    , m_fwManager(new FirewallManager(this))
    , m_hwMonitor(new HardwareMonitor(this))
    , m_overlay(new TaskbarOverlay(nullptr))
    , m_tray(new QSystemTrayIcon(this))
{
    setWindowTitle(QString("%1 v%2").arg(APP_NAME).arg(APP_VERSION));
    resize(1100, 700);
    applyDarkTheme();
    setupTray();
    setupStatusBar();

    // Start monitors
    m_netMonitor->start();
    m_hwMonitor->start();
    m_overlay->show();

    connect(m_netMonitor, &NetworkMonitor::trafficUpdated,
            this, &MainWindow::onTrafficUpdate);
    connect(m_hwMonitor, &HardwareMonitor::hardwareUpdated,
            this, &MainWindow::onHardwareUpdate);
}

MainWindow::~MainWindow()
{
    m_netMonitor->stop();
    m_hwMonitor->stop();
    delete m_overlay;
}

void MainWindow::setupTray()
{
    QMenu *menu = new QMenu(this);
    menu->addAction("Show", this, [this]{ show(); raise(); activateWindow(); });
    menu->addSeparator();
    menu->addAction("Quit", qApp, &QApplication::quit);

    m_tray->setContextMenu(menu);
    m_tray->setToolTip(APP_NAME);
    m_tray->setIcon(QApplication::style()->standardIcon(QStyle::SP_ComputerIcon));
    m_tray->show();

    connect(m_tray, &QSystemTrayIcon::activated,
            this, &MainWindow::onTrayActivated);
}

void MainWindow::setupStatusBar()
{
    m_statusSpeed = new QLabel("↓ 0 B/s  ↑ 0 B/s", this);
    statusBar()->addPermanentWidget(m_statusSpeed);
}

void MainWindow::onTrafficUpdate(const QString &process, quint64 rxBytes, quint64 txBytes)
{
    Q_UNUSED(process)
    // Format and show speeds
    auto fmt = [](quint64 bps) -> QString {
        if (bps >= 1024*1024) return QString::number(bps / (1024.0*1024), 'f', 1) + " MB/s";
        if (bps >= 1024)      return QString::number(bps / 1024.0, 'f', 1) + " KB/s";
        return QString::number(bps) + " B/s";
    };
    m_statusSpeed->setText(QString("↓ %1  ↑ %2").arg(fmt(rxBytes)).arg(fmt(txBytes)));
    m_overlay->updateSpeeds(rxBytes, txBytes);
}

void MainWindow::onHardwareUpdate(double cpu, double ram, double gpu, double temp)
{
    m_overlay->updateHardware(cpu, ram, gpu, temp);
}

void MainWindow::onTrayActivated(QSystemTrayIcon::ActivationReason reason)
{
    if (reason == QSystemTrayIcon::DoubleClick) {
        isVisible() ? hide() : show();
    }
}

void MainWindow::toggleTheme()
{
    m_darkTheme = !m_darkTheme;
    m_darkTheme ? applyDarkTheme() : applyLightTheme();
}

void MainWindow::applyDarkTheme()
{
    qApp->setStyleSheet(R"(
        QMainWindow, QWidget { background:#18181B; color:#E4E4E7; }
        QTabWidget::pane { border:1px solid #3F3F46; }
        QTabBar::tab { background:#27272A; color:#A1A1AA; padding:6px 16px; }
        QTabBar::tab:selected { background:#3B82F6; color:#fff; }
        QPushButton { background:#3B82F6; color:#fff; border-radius:4px; padding:5px 12px; }
        QPushButton:hover { background:#60A5FA; }
        QTableView { gridline-color:#3F3F46; }
        QHeaderView::section { background:#27272A; color:#A1A1AA; }
        QScrollBar:vertical { background:#27272A; width:8px; }
        QScrollBar::handle:vertical { background:#3F3F46; border-radius:4px; }
    )");
}

void MainWindow::applyLightTheme()
{
    qApp->setStyleSheet(R"(
        QMainWindow, QWidget { background:#F4F4F5; color:#27272A; }
        QTabBar::tab { background:#fff; color:#52525B; padding:6px 16px; }
        QTabBar::tab:selected { background:#2563EB; color:#fff; }
        QPushButton { background:#2563EB; color:#fff; border-radius:4px; padding:5px 12px; }
        QPushButton:hover { background:#3B82F6; }
    )");
}
