#include "firewallmanager.h"
#include <QDebug>

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <objbase.h>
  #include <netfw.h>
  #pragma comment(lib, "ole32.lib")
  #pragma comment(lib, "oleaut32.lib")
#endif

FirewallManager::FirewallManager(QObject *parent)
    : QObject(parent)
{
    initialize();
}

FirewallManager::~FirewallManager()
{
#ifdef _WIN32
    if (m_fwRules)  reinterpret_cast<INetFwRules*>(m_fwRules)->Release();
    if (m_fwPolicy) reinterpret_cast<INetFwPolicy2*>(m_fwPolicy)->Release();
    CoUninitialize();
#endif
}

bool FirewallManager::initialize()
{
#ifdef _WIN32
    HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) {
        emit error("CoInitializeEx failed");
        return false;
    }

    INetFwPolicy2 *policy = nullptr;
    hr = CoCreateInstance(__uuidof(NetFwPolicy2), nullptr,
                          CLSCTX_INPROC_SERVER, __uuidof(INetFwPolicy2),
                          reinterpret_cast<void**>(&policy));
    if (FAILED(hr)) {
        emit error("Failed to create INetFwPolicy2");
        return false;
    }

    INetFwRules *rules = nullptr;
    hr = policy->get_Rules(&rules);
    if (FAILED(hr)) {
        policy->Release();
        emit error("Failed to get firewall rules");
        return false;
    }

    m_fwPolicy = policy;
    m_fwRules  = rules;
    m_initialized = true;
    return true;
#else
    return false;
#endif
}

QList<FirewallRule> FirewallManager::getRules()
{
    QList<FirewallRule> result;
#ifdef _WIN32
    if (!m_fwRules) return result;

    INetFwRules *rules = reinterpret_cast<INetFwRules*>(m_fwRules);
    IUnknown *enumUnk = nullptr;
    rules->get__NewEnum(&enumUnk);
    if (!enumUnk) return result;

    IEnumVARIANT *enumVar = nullptr;
    enumUnk->QueryInterface(__uuidof(IEnumVARIANT), reinterpret_cast<void**>(&enumVar));
    enumUnk->Release();
    if (!enumVar) return result;

    VARIANT var;
    VariantInit(&var);
    while (enumVar->Next(1, &var, nullptr) == S_OK) {
        INetFwRule *rule = nullptr;
        if (SUCCEEDED(var.punkVal->QueryInterface(__uuidof(INetFwRule),
                                                  reinterpret_cast<void**>(&rule)))) {
            FirewallRule fr;
            BSTR bName = nullptr, bApp = nullptr;
            rule->get_Name(&bName);
            rule->get_ApplicationName(&bApp);
            if (bName) { fr.name = QString::fromWCharArray(bName); SysFreeString(bName); }
            if (bApp)  { fr.appPath = QString::fromWCharArray(bApp); SysFreeString(bApp); }

            NET_FW_ACTION action;
            rule->get_Action(&action);
            fr.action = (action == NET_FW_ACTION_ALLOW) ? "Allow" : "Block";

            NET_FW_RULE_DIRECTION dir;
            rule->get_Direction(&dir);
            fr.direction = (dir == NET_FW_RULE_DIR_IN) ? "In" : "Out";

            VARIANT_BOOL enabled;
            rule->get_Enabled(&enabled);
            fr.enabled = (enabled == VARIANT_TRUE);

            result.append(fr);
            rule->Release();
        }
        VariantClear(&var);
    }
    enumVar->Release();
#endif
    return result;
}

bool FirewallManager::blockApp(const QString &exePath)
{
#ifdef _WIN32
    if (!m_fwRules) return false;

    INetFwRule *rule = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(NetFwRule), nullptr,
                                  CLSCTX_INPROC_SERVER, __uuidof(INetFwRule),
                                  reinterpret_cast<void**>(&rule));
    if (FAILED(hr)) return false;

    QString appName = QFileInfo(exePath).baseName();
    QString ruleName = "NetGuard_" + appName + "_BLOCK_OUT";

    rule->put_Name(SysAllocString(ruleName.toStdWString().c_str()));
    rule->put_ApplicationName(SysAllocString(exePath.toStdWString().c_str()));
    rule->put_Action(NET_FW_ACTION_BLOCK);
    rule->put_Direction(NET_FW_RULE_DIR_OUT);
    rule->put_Enabled(VARIANT_TRUE);

    hr = reinterpret_cast<INetFwRules*>(m_fwRules)->Add(rule);
    rule->Release();

    if (SUCCEEDED(hr)) { emit rulesChanged(); return true; }
#endif
    return false;
}

bool FirewallManager::allowApp(const QString &exePath)
{
#ifdef _WIN32
    if (!m_fwRules) return false;

    INetFwRule *rule = nullptr;
    HRESULT hr = CoCreateInstance(__uuidof(NetFwRule), nullptr,
                                  CLSCTX_INPROC_SERVER, __uuidof(INetFwRule),
                                  reinterpret_cast<void**>(&rule));
    if (FAILED(hr)) return false;

    QString appName = QFileInfo(exePath).baseName();
    QString ruleName = "NetGuard_" + appName + "_ALLOW_OUT";

    rule->put_Name(SysAllocString(ruleName.toStdWString().c_str()));
    rule->put_ApplicationName(SysAllocString(exePath.toStdWString().c_str()));
    rule->put_Action(NET_FW_ACTION_ALLOW);
    rule->put_Direction(NET_FW_RULE_DIR_OUT);
    rule->put_Enabled(VARIANT_TRUE);

    hr = reinterpret_cast<INetFwRules*>(m_fwRules)->Add(rule);
    rule->Release();

    if (SUCCEEDED(hr)) { emit rulesChanged(); return true; }
#endif
    return false;
}

bool FirewallManager::removeRule(const QString &ruleName)
{
#ifdef _WIN32
    if (!m_fwRules) return false;
    BSTR bName = SysAllocString(ruleName.toStdWString().c_str());
    HRESULT hr = reinterpret_cast<INetFwRules*>(m_fwRules)->Remove(bName);
    SysFreeString(bName);
    if (SUCCEEDED(hr)) { emit rulesChanged(); return true; }
#endif
    return false;
}

bool FirewallManager::enableLockdownMode(bool enable)
{
#ifdef _WIN32
    if (!m_fwPolicy) return false;

    INetFwPolicy2 *policy = reinterpret_cast<INetFwPolicy2*>(m_fwPolicy);
    NET_FW_ACTION outAction = enable ? NET_FW_ACTION_BLOCK : NET_FW_ACTION_ALLOW;

    policy->put_DefaultOutboundAction(NET_FW_PROFILE2_DOMAIN,  outAction);
    policy->put_DefaultOutboundAction(NET_FW_PROFILE2_PRIVATE, outAction);
    policy->put_DefaultOutboundAction(NET_FW_PROFILE2_PUBLIC,  outAction);

    emit rulesChanged();
    return true;
#endif
    return false;
}
