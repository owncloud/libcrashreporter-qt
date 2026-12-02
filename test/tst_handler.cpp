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
        QCOMPARE(QString::fromUtf8(handler.crashReporterChar()), reporter);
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
        QCOMPARE(QString::fromUtf8(handler.crashReporterChar()), reporter);
    }

    void keepsAMissingReporterAsGiven()
    {
        QTemporaryDir dumps;
        QVERIFY(dumps.isValid());
        // Neither an existing path nor next to the application or in ../libexec.
        CrashReporter::Handler handler(dumps.path(), true, QStringLiteral("no_such_reporter"));
        QCOMPARE(QString::fromUtf8(handler.crashReporterChar()), executableName(QStringLiteral("no_such_reporter")));
    }
};

QTEST_GUILESS_MAIN(TestHandler)
#include "tst_handler.moc"
