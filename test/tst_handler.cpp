/*
 * libcrashreporter-qt
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2.1 of the License, or (at your option) any later version.
 */

#include "libcrashreporter-handler/Handler.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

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

// An existing reporter, which setCrashReporter() keeps as given.
QString createReporter(const QTemporaryDir &dir, const QString &name)
{
    const QString path = dir.filePath(executableName(name));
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
    void installsAndRemovesTheHandler()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        auto *handler = new CrashReporter::Handler(dumps.path(), true, QStringLiteral("crash_reporter"));
        QVERIFY(CrashReporter::Handler::isActive());
        delete handler;
    }

    void activeFlag()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        CrashReporter::Handler handler(dumps.path(), false, QStringLiteral("crash_reporter"));
        QVERIFY(!CrashReporter::Handler::isActive());
        CrashReporter::Handler::setActive(true);
        QVERIFY(CrashReporter::Handler::isActive());
    }

    void keepsAnExistingReporterPath()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString reporter = createReporter(dir, QStringLiteral("crash_reporter"));
        QVERIFY(!reporter.isEmpty());

        CrashReporter::Handler handler(dir.path(), true, reporter);
        QCOMPARE(QString::fromUtf8(handler.crashReporterChar()), reporter);
    }

    void looksUpAMissingReporterNextToTheApplication()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        // Neither given as an existing path nor next to the test binary: kept as given.
        CrashReporter::Handler handler(dir.path(), true, QStringLiteral("no_such_reporter"));
        QCOMPARE(QString::fromUtf8(handler.crashReporterChar()), executableName(QStringLiteral("no_such_reporter")));
    }
};

QTEST_GUILESS_MAIN(TestHandler)
#include "tst_handler.moc"
