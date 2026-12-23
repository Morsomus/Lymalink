/////////////////////////////////////////////////////////
// File: main.cpp
// Date: 2026-05-22
// Author: Morsomus
// Copyright: see /LICENSE
// Description: Lymalinkd Service entry
/////////////////////////////////////////////////////////

#include "Lymalinkd.h"
#include "tools/Logger.h"

#include <QApplication>
#include <QCoreApplication>
#include <QFileInfo>
#include <QDir>
#include <memory>

#include <chrono>
#include <cstring>
#include <thread>
#if defined(_WIN32)
    #include <windows.h>
#endif

/////////////////////////////////////////////////////////////////////

int main(int argc, char* argv[])
{
#if defined(_WIN32)
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    HANDLE instanceMutex = CreateMutexW(nullptr, FALSE, L"Local\\LymalinkdSession");
    if (instanceMutex == nullptr)
    {
        return 1;
    }
    if (GetLastError() == ERROR_ALREADY_EXISTS)
    {
        CloseHandle(instanceMutex);
        return 0;
    }
#else
    // Block before Qt creates threads; signalfd owns shutdown delivery.
    sigset_t mask;
    sigemptyset(&mask);
    sigaddset(&mask, SIGTERM);
    sigaddset(&mask, SIGINT);
    const int signalError = pthread_sigmask(SIG_BLOCK, &mask, nullptr);
    if (signalError != 0)
    {
        Logger::Instance().Init();
        Logger::Instance().Log(Urgency::Critical, "main", __func__, "pthread_sigmask failed: %s", std::strerror(signalError));
        return 1;
    }

    // The installer bundles Qt beside the existing frontend runtime.
    const QFileInfo executable(QFileInfo("/proc/self/exe").symLinkTarget());
    const QString plugins = executable.dir().absoluteFilePath("../lib/lymalink/frontend/plugins");
    if (QFileInfo::exists(plugins))
    {
        QCoreApplication::addLibraryPath(plugins);
    }

    // Use native Wayland for reliable overlay pointer input over KDE games
    const bool nativeWaylandOverlay = !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY")
        && qEnvironmentVariable("XDG_CURRENT_DESKTOP").split(':').contains("KDE", Qt::CaseInsensitive);
    if (nativeWaylandOverlay)
    {
        qputenv("QT_QPA_PLATFORM", "wayland");
    }
    else if (!qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && !qEnvironmentVariableIsEmpty("DISPLAY"))
    {
        // Other Wayland desktops retain XWayland positioning
        qputenv("QT_QPA_PLATFORM", "xcb");
    }

    std::unique_ptr<QCoreApplication> app;
    if (!qEnvironmentVariableIsEmpty("DISPLAY") || !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY"))
    {
        auto gui = std::make_unique<QApplication>(argc, argv);
        gui->setQuitOnLastWindowClosed(false);
        app = std::move(gui);
    }
    else
    {
        app = std::make_unique<QCoreApplication>(argc, argv);
    }
#endif

    Logger::Instance().Init();
    std::this_thread::sleep_for(std::chrono::seconds(2));

    Lymalinkd lymalinkd;
    Error err = lymalinkd.Main();

#if defined(_WIN32)
    CloseHandle(instanceMutex);
#endif
    return err == Error::NoError ? 0 : 1;
}
