#include <QApplication>
#include <QSharedMemory>
#include <QMessageBox>
#include "core/mainwindow.h"
#include "core/version.h"

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
  #include <shellapi.h>

// Request UAC elevation if not already admin
static bool isAdmin()
{
    BOOL isAdmin = FALSE;
    PSID adminGroup = nullptr;
    SID_IDENTIFIER_AUTHORITY ntAuth = SECURITY_NT_AUTHORITY;
    if (AllocateAndInitializeSid(&ntAuth, 2,
            SECURITY_BUILTIN_DOMAIN_RID, DOMAIN_ALIAS_RID_ADMINS,
            0,0,0,0,0,0, &adminGroup)) {
        CheckTokenMembership(nullptr, adminGroup, &isAdmin);
        FreeSid(adminGroup);
    }
    return isAdmin == TRUE;
}

static void relaunchAsAdmin()
{
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    ShellExecuteW(nullptr, L"runas", path, nullptr, nullptr, SW_SHOWNORMAL);
}
#endif

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(APP_NAME);
    app.setApplicationVersion(APP_VERSION);
    app.setOrganizationName(APP_PUBLISHER);

#ifdef _WIN32
    if (!isAdmin()) {
        int choice = QMessageBox::warning(nullptr, APP_NAME,
            "Administrator privileges are required for packet capture and firewall management.\n"
            "Relaunch as Administrator?",
            QMessageBox::Yes | QMessageBox::No);
        if (choice == QMessageBox::Yes) {
            relaunchAsAdmin();
        }
        return 0;
    }
#endif

    // Single-instance guard
    QSharedMemory guard("UltimateNetGuard_SingleInstance");
    if (!guard.create(1)) {
        QMessageBox::information(nullptr, APP_NAME, "Already running.");
        return 0;
    }

    MainWindow w;
    w.show();
    return app.exec();
}
