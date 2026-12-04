#include "PythonPluginHost.h"

PythonPluginHost::PythonPluginHost(QObject *parent) : QObject(parent) {
    connect(&process_, &QProcess::readyReadStandardOutput,
            this, &PythonPluginHost::readStandardOutput);
    connect(&process_, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError) {
                emit hostError(process_.errorString());
            });
}

bool PythonPluginHost::start(const QString &pythonExecutable,
                             const QString &hostScript,
                             const QStringList &arguments) {
    if (process_.state() != QProcess::NotRunning) {
        return true;
    }
    QStringList args{hostScript};
    args.append(arguments);
    process_.setProgram(pythonExecutable);
    process_.setArguments(args);
    process_.setProcessChannelMode(QProcess::SeparateChannels);
    process_.start();
    return process_.waitForStarted(3000);
}

void PythonPluginHost::stop() {
    if (process_.state() == QProcess::NotRunning) {
        return;
    }
    process_.terminate();
    if (!process_.waitForFinished(1500)) {
        process_.kill();
        process_.waitForFinished(1500);
    }
}

bool PythonPluginHost::isRunning() const {
    return process_.state() == QProcess::Running;
}

bool PythonPluginHost::sendMessage(const QByteArray &jsonLine) {
    if (process_.state() != QProcess::Running) {
        return false;
    }
    QByteArray message = jsonLine;
    if (!message.endsWith('\\n')) {
        message.append('\\n');
    }
    return process_.write(message) == message.size();
}

void PythonPluginHost::readStandardOutput() {
    pending_.append(process_.readAllStandardOutput());
    while (true) {
        const auto newline = pending_.indexOf('\n');
        if (newline < 0) {
            break;
        }
        const auto line = pending_.left(newline).trimmed();
        pending_.remove(0, newline + 1);
        if (!line.isEmpty()) {
            emit messageReceived(line);
        }
    }
}
