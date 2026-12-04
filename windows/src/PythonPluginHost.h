#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>

class PythonPluginHost final : public QObject {
    Q_OBJECT

public:
    explicit PythonPluginHost(QObject *parent = nullptr);
    bool start(const QString &pythonExecutable, const QString &hostScript,
               const QStringList &arguments = {});
    void stop();
    bool isRunning() const;
    bool sendMessage(const QByteArray &jsonLine);

signals:
    void messageReceived(const QByteArray &jsonLine);
    void hostError(const QString &message);

private slots:
    void readStandardOutput();

private:
    QProcess process_;
    QByteArray pending_;
};
