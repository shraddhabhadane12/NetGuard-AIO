#include "taskbaroverlay.h"
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QPainter>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

TaskbarOverlay::TaskbarOverlay(QWidget *parent)
    : QWidget(parent,
              Qt::Tool | Qt::FramelessWindowHint |
              Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus)
{
    setAttribute(Qt::WA_TranslucentBackground);
    setAttribute(Qt::WA_ShowWithoutActivating);

    m_layout    = new QHBoxLayout(this);
    m_downLabel = new QLabel("↓ 0 B/s", this);
    m_upLabel   = new QLabel("↑ 0 B/s", this);
    m_hwLabel   = new QLabel("CPU:0%", this);

    m_layout->setContentsMargins(6, 2, 6, 2);
    m_layout->setSpacing(8);
    m_layout->addWidget(m_downLabel);
    m_layout->addWidget(m_upLabel);
    m_layout->addWidget(m_hwLabel);

    QString labelStyle = "color:#E4E4E7; font:9pt 'Segoe UI'; background:transparent;";
    m_downLabel->setStyleSheet(labelStyle);
    m_upLabel->setStyleSheet(labelStyle);
    m_hwLabel->setStyleSheet(labelStyle);

    setupWindow();
    adjustSize();
}

void TaskbarOverlay::setupWindow()
{
#ifdef _WIN32
    // Make overlay a child of the taskbar
    HWND tray = FindWindowW(L"Shell_TrayWnd", nullptr);
    if (tray) {
        HWND overlay = reinterpret_cast<HWND>(winId());
        // Remove from taskbar button area
        SetWindowLongPtr(overlay, GWL_EXSTYLE,
                         GetWindowLongPtr(overlay, GWL_EXSTYLE) |
                         WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);
        // Position near system tray
        RECT trayRect{};
        GetWindowRect(tray, &trayRect);
        int x = trayRect.right - width() - 200;
        int y = trayRect.top + (trayRect.bottom - trayRect.top - height()) / 2;
        move(x, y);
    }
    // Ensure always-on-top
    HWND overlay = reinterpret_cast<HWND>(winId());
    SetWindowPos(overlay, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
#endif
}

void TaskbarOverlay::updateSpeeds(quint64 rxBps, quint64 txBps)
{
    m_downLabel->setText("↓ " + formatSpeed(rxBps));
    m_upLabel->setText("↑ " + formatSpeed(txBps));
    adjustSize();
}

void TaskbarOverlay::updateHardware(double cpu, double ram, double gpu, double temp)
{
    Q_UNUSED(gpu)
    m_hwLabel->setText(
        QString("C%1%  R%2G  T%3°")
            .arg(static_cast<int>(cpu))
            .arg(ram, 0, 'f', 1)
            .arg(static_cast<int>(temp))
    );
    adjustSize();
}

void TaskbarOverlay::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(QColor(24, 24, 27, 200));   // Zinc-900 semi-transparent
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect(), 4, 4);
}

void TaskbarOverlay::mousePressEvent(QMouseEvent *e)
{
    if (e->button() == Qt::LeftButton) {
        m_dragging  = true;
        m_dragStart = e->globalPos() - frameGeometry().topLeft();
    }
}

void TaskbarOverlay::mouseMoveEvent(QMouseEvent *e)
{
    if (m_dragging && (e->buttons() & Qt::LeftButton))
        move(e->globalPos() - m_dragStart);
}

void TaskbarOverlay::contextMenuEvent(QContextMenuEvent *e)
{
    QMenu menu(this);
    menu.addAction("Reset Position", this, [this]{ setupWindow(); });
    menu.addSeparator();
    menu.addAction("Hide Overlay", this, &QWidget::hide);
    menu.exec(e->globalPos());
}

QString TaskbarOverlay::formatSpeed(quint64 bps)
{
    if (bps >= 1024*1024) return QString::number(bps / (1024.0*1024), 'f', 1) + " MB/s";
    if (bps >= 1024)      return QString::number(bps / 1024.0, 'f', 1) + " KB/s";
    return QString::number(bps) + " B/s";
}
