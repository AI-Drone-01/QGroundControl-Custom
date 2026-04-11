#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QObject>
#include <QtCore/QTimer>
#include <QtSerialPort/QSerialPort>

Q_DECLARE_LOGGING_CATEGORY(ViewproSerialBridgeLog)

class ViewproSerialBridge : public QObject
{
    Q_OBJECT

public:
    struct CommandSpec {
        QByteArray packet;
        QByteArray stopPacket;
        int stopDelayMs = 0;
    };

    explicit ViewproSerialBridge(QObject *parent = nullptr);

    [[nodiscard]] bool connected() const;
    [[nodiscard]] QString status() const;

    void configure(const QString &portName, int baudRate);
    bool connectBridge();
    void disconnectBridge();
    bool sendCommand(const QString &command);

signals:
    void connectedChanged(bool connected);
    void statusChanged();

private slots:
    void _handleError(QSerialPort::SerialPortError error);
    void _sendPendingStopPacket();

private:
    [[nodiscard]] bool _ensureOpen();
    [[nodiscard]] bool _writePacket(const QByteArray &packet, const QString &label);
    [[nodiscard]] static QByteArray _packetFromHex(const char *hex);
    [[nodiscard]] static CommandSpec _commandSpec(const QString &command);
    void _setStatus(const QString &status);

    QSerialPort _serial;
    QTimer _stopTimer;
    QByteArray _pendingStopPacket;
    QString _status;
    QString _portName;
    int _baudRate = 115200;
};
