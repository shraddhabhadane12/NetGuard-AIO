#pragma once

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>

class TaskbarOverlay : public QWidget
{
    Q_OBJECT

public:
    explicit TaskbarOverlay(QWidget *parent = nullptr);

    void updateSpeeds(quint64 rxBps, quint64 txBps);
    void updateHardware(double cpu, double ram, double gpu, double temp);

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;
    void paintEvent(QPaintEvent *e) override;

private:
    void setupWindow();
    void embedInTaskbar();
    QString formatSpeed(quint64 bps);

    QLabel      *m_downLabel;
    QLabel      *m_upLabel;
    QLabel      *m_hwLabel;
    QHBoxLayout *m_layout;
    QPoint       m_dragStart;
    bool         m_dragging = false;
};
