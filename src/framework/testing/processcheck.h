#ifndef MUSE_TESTING_PROCESSCHECK_H
#define MUSE_TESTING_PROCESSCHECK_H

#include <QStringLiteral>
#include <QProcessEnvironment>
#include <QMessageLogContext>
#include <QList>
#include <QDebug>
#include <QtSystemDetection>
#include <chrono>
#ifdef Q_OS_MACOS
#include <csignal>
#endif
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <string>
#include <gtest/gtest.h>
#include <QByteArray>
#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QProcess>
#include <QString>
#include <QTextStream>
#include <QTimer>

#include "testregistry.h"

namespace muse::testregistry {
enum class ExpectedProcessExit : std::uint8_t {
    Success,
    Failure,
};

inline constexpr int PROCESS_CHECK_TIMEOUT_MS = 1000;
inline constexpr int PROCESS_CHECK_STARTUP_MS = 5000;
inline constexpr int PROCESS_CHECK_TIMED_OUT = 124;
inline constexpr int PROCESS_CHECK_THREW = 125;
inline constexpr int PROCESS_CHECK_RETURNED = 126;
inline constexpr int PROCESS_CHECK_ERROR_LIMIT = 512;
inline constexpr const char* PROCESS_CHECK_READY = "mslite-process-check-ready\n";

[[noreturn]] inline void failProcessCheckDeadline()
{
    qCritical() << "Process check exceeded its one-second deadline";
    std::_Exit(PROCESS_CHECK_TIMED_OUT);
}

inline auto stopProcessCheck(QProcess& child) -> bool
{
    if (child.state() == QProcess::NotRunning) {
        return true;
    }
    child.kill();
    return child.waitForFinished(PROCESS_CHECK_TIMEOUT_MS) || child.state() == QProcess::NotRunning;
}

inline auto processCheckError(const char* reason, const QByteArray& error, bool stopped) -> ::testing::AssertionResult
{
    return ::testing::AssertionFailure() << reason << (stopped ? "" : "; child did not stop after kill")
                                         << "; stderr: " << error.right(PROCESS_CHECK_ERROR_LIMIT).toStdString();
}

inline auto processCheckFailure(QProcess& child, const char* reason) -> ::testing::AssertionResult
{
    const bool stopped = stopProcessCheck(child);
    return processCheckError(reason, child.readAllStandardError(), stopped);
}

template<typename Statement>
[[noreturn]] void executeProcessCheck(const Statement& statement)
{
    qInstallMessageHandler(nullptr);
    QTimer::singleShot(std::chrono::milliseconds(PROCESS_CHECK_TIMEOUT_MS), failProcessCheckDeadline);
    QTextStream output(stdout);
    output << PROCESS_CHECK_READY;
    output.flush();
    if (output.status() != QTextStream::Ok) {
        std::_Exit(PROCESS_CHECK_THREW);
    }
#if GTEST_HAS_EXCEPTIONS
    try {
        statement();
    } catch (...) {
        std::_Exit(PROCESS_CHECK_THREW);
    }
#else
    statement();
#endif
    std::_Exit(PROCESS_CHECK_RETURNED);
}

inline auto runProcessCheck(int line, ExpectedProcessExit expected, const QByteArray& expectedError) -> ::testing::AssertionResult
{
    const auto* test = ::testing::UnitTest::GetInstance()->current_test_info();
    if (test == nullptr || line <= 0 || (expected != ExpectedProcessExit::Success && expected != ExpectedProcessExit::Failure)) {
        return ::testing::AssertionFailure() << "Invalid process check context";
    }
    QProcess child;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert(QString::fromLatin1(PROCESS_CHECK_ENV), QString::number(line));
    environment.insert(QStringLiteral("QT_FORCE_STDERR_LOGGING"), QStringLiteral("1"));
    child.setProcessEnvironment(environment);
    const QString filter = QStringLiteral("--gtest_filter=%1.%2")
                           .arg(QString::fromUtf8(test->test_suite_name()), QString::fromUtf8(test->name()));
    const QDeadlineTimer startup(PROCESS_CHECK_STARTUP_MS);
    child.start(QCoreApplication::applicationFilePath(), { filter });
    if (!child.waitForStarted(static_cast<int>(startup.remainingTime()))) {
        return processCheckFailure(child, "Process check child did not start within its deadline");
    }
    const QByteArray ready(PROCESS_CHECK_READY);
    QByteArray output = child.readAllStandardOutput();
    while (!output.contains(ready) && child.waitForReadyRead(static_cast<int>(startup.remainingTime()))) {
        output += child.readAllStandardOutput();
    }
    output += child.readAllStandardOutput();
    if (!output.contains(ready)) {
        return processCheckFailure(child, "Process check child did not reach its deadline boundary");
    }
    if (child.state() != QProcess::NotRunning && !child.waitForFinished(PROCESS_CHECK_TIMEOUT_MS)) {
        return processCheckFailure(child, "Process check exceeded its one-second deadline");
    }
    const int code = child.exitCode();
    const auto status = child.exitStatus();
    const QByteArray error = child.readAllStandardError();
    if (status == QProcess::NormalExit && code >= PROCESS_CHECK_TIMED_OUT && code <= PROCESS_CHECK_RETURNED) {
        return processCheckError("Process check timed out, threw or returned without exiting", error, true);
    }
    const bool success = status == QProcess::NormalExit && code == EXIT_SUCCESS;
    if ((expected == ExpectedProcessExit::Success) != success) {
        return processCheckError("Process check exit status did not match", error, true);
    }
    if (!error.contains(expectedError)) {
        return processCheckError("Process check stderr did not contain its required text", error, true);
    }
    return ::testing::AssertionSuccess();
}

template<typename Statement>
auto processCheck(int line, ExpectedProcessExit expected, const QByteArray& expectedError,
                  const Statement& statement) -> ::testing::AssertionResult
{
    const auto selected = processCheckLine();
    if (selected) {
        if (*selected == line) {
#ifdef Q_OS_MACOS
            if (expected == ExpectedProcessExit::Failure) {
                const auto onAbort = [](int) -> void {
                    std::_Exit(EXIT_FAILURE);
                };
                const struct sigaction action { {
                                                    onAbort,
                                                }, 0, 0, };
                if (sigaction(SIGABRT, &action, nullptr) != 0) {
                    std::_Exit(PROCESS_CHECK_THREW);
                }
            }
#endif
            executeProcessCheck(statement);
        }
        return ::testing::AssertionSuccess();
    }
    return runProcessCheck(line, expected, expectedError);
}
}

#endif
