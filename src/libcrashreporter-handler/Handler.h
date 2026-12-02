/*
 * libcrashreporter-qt
 *
 * Copyright (C) 2010-2011  Christian Muehlhaeuser <muesli@tomahawk-player.org>
 * Copyright (C) 2014       Dominik Schmidt <dev@dominik-schmidt.de>
 * Copyright (C) 2016       Teo Mrnjavac <teo@kde.org>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see <http://www.gnu.org/licenses/>.
 */

#include <vector>
#include <QtGlobal>

class QString;
class QCoreApplication;

namespace google_breakpad
{
    class ExceptionHandler;
}

namespace CrashReporter
{

#ifdef ENABLE_GPL_CODE
static bool GetCrashInfo( const void* crash_context, size_t crash_context_size, void* context );
#endif

class Handler
{
    const char* m_crashReporterChar = nullptr; // yes! It MUST be const char[]
    const wchar_t* m_crashReporterWChar = nullptr;
    // Replaced reporter paths (and application data): the installed exception handler may still be
    // reading them, so they are freed with the handler.
    std::vector<const char*> m_replacedChar;
    std::vector<const wchar_t*> m_replacedWChar;
#ifdef ENABLE_GPL_CODE
    int m_pid = -1;
    int m_signalNumber = -1;
    const char* m_applicationName = nullptr;
    const char* m_executablePath = nullptr;
    const char* m_applicationVersion = nullptr;
    int m_threadId = -1;

    friend bool CrashReporter::GetCrashInfo( const void* crash_context, size_t crash_context_size, void* context );
#endif

public:
    Handler(const QString& dumpFolderPath, bool active, const QString& crashReporter );
    virtual ~Handler();

    // Owns the exception handler and the strings its callbacks read.
    Handler(const Handler&) = delete;
    Handler& operator=(const Handler&) = delete;

    static void setActive( bool enabled );
    static bool isActive();

    void setCrashReporter( const QString& crashReporter );
    const char* crashReporterChar() const { return m_crashReporterChar; }
    const wchar_t* crashReporterWChar() const { return m_crashReporterWChar; }

#ifdef ENABLE_GPL_CODE
    void setApplicationData( const QCoreApplication* app );
    int pid() const { return m_pid; }
    int signalNumber() const { return m_signalNumber; }
    const char* applicationName() const { return m_applicationName; }
    const char* executablePath() const { return m_executablePath; }
    const char* applicationVersion() const { return m_applicationVersion; }
    int threadId() const { return m_threadId; }
#endif

private:
    google_breakpad::ExceptionHandler* m_crash_handler = nullptr;
};

}
#undef char
