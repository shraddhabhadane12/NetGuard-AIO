#pragma once

#include <QObject>
#include <QString>
#include <QList>

struct FirewallRule {
    QString name;
    QString appPath;
    QString direction;  // "In" or "Out"
    QString action;     // "Allow" or "Block"
    bool    enabled = true;
};

class FirewallManager : public QObject
{
    Q_OBJECT

public:
    explicit FirewallManager(QObject *parent = nullptr);
    ~FirewallManager();

    bool initialize();
    QList<FirewallRule> getRules();
    bool blockApp(const QString &exePath);
    bool allowApp(const QString &exePath);
    bool removeRule(const QString &ruleName);
    bool enableLockdownMode(bool enable);

signals:
    void rulesChanged();
    void error(const QString &msg);

private:
    bool        m_initialized = false;

#ifdef _WIN32
    void       *m_fwPolicy = nullptr;   // INetFwPolicy2*
    void       *m_fwRules  = nullptr;   // INetFwRules*
#endif
};
