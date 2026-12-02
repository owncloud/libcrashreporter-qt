/*
 * libcrashreporter-qt
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#include "libcrashreporter-handler/Handler.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

// The reporter path as the crash callbacks read it: UTF-8 (Linux, macOS) and wchar_t (Windows).
// A macro, so that a failure ends the test function.
#define COMPARE_REPORTER(handler, expected)                                       \
    do {                                                                          \
        QVERIFY((handler).crashReporterChar());                                   \
        QVERIFY((handler).crashReporterWChar());                                  \
        QCOMPARE(QString::fromUtf8((handler).crashReporterChar()), (expected));   \
        QCOMPARE(QString::fromWCharArray((handler).crashReporterWChar()), (expected)); \
    } while (false)

namespace {
// What the handler appends on Windows.
QString executableName(const QString &name)
{
#ifdef Q_OS_WIN
    return name + QStringLiteral(".exe");
#else
    return name;
#endif
}

QString createReporter(const QString &dir, const QString &name)
{
    const QString path = QDir(dir).filePath(executableName(name));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return {};
    }
    return path;
}
}

class TestHandler : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    // Only that constructing and destroying it works: whether breakpad's handler is installed is
    // not observable from here.
    void constructsAndDestroysTheHandler()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        auto *handler = new CrashReporter::Handler(dumps.path(), true, QStringLiteral("crash_reporter"));
        delete handler;
    }

    // Breakpad's macOS handler thread used to read the handler after it was deleted when it was
    // deleted soon after it was created (see 3rdparty/breakpad/CMakeLists.txt); ASan caught it
    // within a few hundred iterations.
    void constructsAndDestroysRepeatedly()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        for (int i = 0; i < 300; ++i) {
            CrashReporter::Handler handler(dumps.path(), true, QStringLiteral("crash_reporter"));
        }
    }

    void activeFlag()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        {
            CrashReporter::Handler handler(dumps.path(), true, QStringLiteral("crash_reporter"));
            QVERIFY(CrashReporter::Handler::isActive());
        }
        CrashReporter::Handler handler(dumps.path(), false, QStringLiteral("crash_reporter"));
        QVERIFY(!CrashReporter::Handler::isActive());
        CrashReporter::Handler::setActive(true);
        QVERIFY(CrashReporter::Handler::isActive());
    }

    void keepsAnExistingReporterPath()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // An existing path is kept as given.
        const QString reporter = createReporter(dir.path(), QStringLiteral("crash_reporter"));
        QVERIFY(!reporter.isEmpty());

        CrashReporter::Handler handler(dir.path(), true, reporter);
        COMPARE_REPORTER(handler, reporter);
    }

    void keepsANonAsciiReporterPath()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // Longer in UTF-8 than in UTF-16 code units, and outside the BMP (a surrogate pair in
        // UTF-16, one wchar_t on Linux and macOS).
        const QString reporter = createReporter(dir.path(), QStringLiteral("crash_reporter_\u00e4\u00f6\u00fc_\u65e5\u672c_\U0001F600"));
        QVERIFY(!reporter.isEmpty());

        CrashReporter::Handler handler(dir.path(), true, reporter);
        COMPARE_REPORTER(handler, reporter);
    }

    void replacesTheReporter()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString first = createReporter(dir.path(), QStringLiteral("first_reporter"));
        const QString second = createReporter(dir.path(), QStringLiteral("second_reporter_\u00e4"));
        QVERIFY(!first.isEmpty());
        QVERIFY(!second.isEmpty());

        CrashReporter::Handler handler(dir.path(), true, first);
        COMPARE_REPORTER(handler, first);
        handler.setCrashReporter(second);
        COMPARE_REPORTER(handler, second);
    }

    void findsAReporterNextToTheApplication()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        const QString name = QStringLiteral("tst_handler_reporter");
        const QString reporter = createReporter(QCoreApplication::applicationDirPath(), name);
        if (reporter.isEmpty()) {
            QSKIP("the application directory is not writable");
        }
        // The bare name is checked relative to the working directory first: not the
        // application directory here, or the name would be kept as given.
        const QString previousDir = QDir::currentPath();
        QVERIFY(QDir::setCurrent(dumps.path()));
        CrashReporter::Handler handler(dumps.path(), true, name);
        QDir::setCurrent(previousDir);
        QFile::remove(reporter);
        COMPARE_REPORTER(handler, reporter);
    }

    void keepsAMissingReporterAsGiven()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        // Neither an existing path nor next to the application or in ../libexec.
        CrashReporter::Handler handler(dumps.path(), true, QStringLiteral("no_such_reporter"));
        COMPARE_REPORTER(handler, executableName(QStringLiteral("no_such_reporter")));
    }
};

QTEST_GUILESS_MAIN(TestHandler)
#include "tst_handler.moc"
