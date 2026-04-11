#include "ViewproSerialBridge.h"

#include "QGCLoggingCategory.h"

#include <QtCore/QSignalBlocker>

QGC_LOGGING_CATEGORY(ViewproSerialBridgeLog, "Custom.ViewproSerialBridge")

namespace {

using CommandSpec = ViewproSerialBridge::CommandSpec;

static constexpr auto kCenterPacket = "55AADC1130040000000000000000000000000025";
static constexpr auto kStopTurnPacket = "55AADC1130010000000000000000000000000020";
static constexpr auto kYawLeftPacket = "55AADC113001FC180000000000000000000000C4";
static constexpr auto kYawRightPacket = "55AADC11300103E80000000000000000000000CB";
static constexpr auto kPitchUpPacket = "55AADC1130010000FC18000000000000000000C4";
static constexpr auto kPitchDownPacket = "55AADC113001000003E8000000000000000000CB";
static constexpr auto kZoomInPacket = "55AADC11300F0000000000000000027800000054";
static constexpr auto kZoomOutPacket = "55AADC11300F0000000000000000023800000014";
static constexpr auto kZoomStopPacket = "55AADC11300F000000000000000000400000006E";

} // namespace

ViewproSerialBridge::ViewproSerialBridge(QObject *parent)
    : QObject(parent)
{
    _stopTimer.setSingleShot(true);
    _serial.setDataBits(QSerialPort::Data8);
    _serial.setParity(QSerialPort::NoParity);
    _serial.setStopBits(QSerialPort::OneStop);
    _serial.setFlowControl(QSerialPort::NoFlowControl);

    connect(&_serial, &QSerialPort::errorOccurred, this, &ViewproSerialBridge::_handleError);
    connect(&_stopTimer, &QTimer::timeout, this, &ViewproSerialBridge::_sendPendingStopPacket);

    _setStatus(tr("Viewpro bridge idle"));
}

bool ViewproSerialBridge::connected() const
{
    return _serial.isOpen();
}

QString ViewproSerialBridge::status() const
{
    return _status;
}

void ViewproSerialBridge::configure(const QString &portName, int baudRate)
{
    const QString trimmedPort = portName.trimmed();
    const QString nextPort = trimmedPort.isEmpty() ? QStringLiteral("/dev/ttyUSB0") : trimmedPort;
    const int nextBaudRate = std::clamp(baudRate, 1200, 3000000);

    const bool configChanged = (_portName != nextPort) || (_baudRate != nextBaudRate);
    _portName = nextPort;
    _baudRate = nextBaudRate;

    if (_serial.isOpen() && configChanged) {
        disconnectBridge();
    }
}

bool ViewproSerialBridge::connectBridge()
{
    return _ensureOpen();
}

void ViewproSerialBridge::disconnectBridge()
{
    _stopTimer.stop();
    _pendingStopPacket.clear();

    if (_serial.isOpen()) {
        _serial.close();
        _setStatus(tr("Disconnected from %1").arg(_portName));
        emit connectedChanged(false);
    } else {
        _setStatus(tr("Viewpro bridge idle"));
    }
}

bool ViewproSerialBridge::sendCommand(const QString &command)
{
    const CommandSpec spec = _commandSpec(command);
    if (spec.packet.isEmpty()) {
        _setStatus(tr("Unsupported Viewpro command: %1").arg(command));
        return false;
    }

    if (!_ensureOpen()) {
        return false;
    }

    if (!_writePacket(spec.packet, command)) {
        return false;
    }

    if (!spec.stopPacket.isEmpty() && spec.stopDelayMs > 0) {
        _pendingStopPacket = spec.stopPacket;
        _stopTimer.start(spec.stopDelayMs);
    } else {
        _pendingStopPacket.clear();
    }

    return true;
}

void ViewproSerialBridge::_handleError(QSerialPort::SerialPortError error)
{
    if (error == QSerialPort::NoError) {
        return;
    }

    const QString text = _serial.errorString().isEmpty()
        ? tr("Serial bridge error")
        : _serial.errorString();
    qCWarning(ViewproSerialBridgeLog) << "Serial error:" << error << text;
    _setStatus(tr("Viewpro bridge error: %1").arg(text));

    if (_serial.isOpen() && error != QSerialPort::TimeoutError) {
        _serial.close();
        emit connectedChanged(false);
    }
}

void ViewproSerialBridge::_sendPendingStopPacket()
{
    if (_pendingStopPacket.isEmpty() || !_serial.isOpen()) {
        return;
    }

    const QByteArray stopPacket = _pendingStopPacket;
    _pendingStopPacket.clear();
    (void) _writePacket(stopPacket, QStringLiteral("stop"));
}

bool ViewproSerialBridge::_ensureOpen()
{
    if (_serial.isOpen()) {
        return true;
    }

    if (_portName.isEmpty()) {
        _portName = QStringLiteral("/dev/ttyUSB0");
    }

    _serial.setPortName(_portName);
    _serial.setBaudRate(_baudRate);

    if (!_serial.open(QIODevice::ReadWrite)) {
        _setStatus(tr("Failed to open %1: %2").arg(_portName, _serial.errorString()));
        return false;
    }

    _setStatus(tr("Connected to %1 @ %2").arg(_portName).arg(_baudRate));
    emit connectedChanged(true);
    return true;
}

bool ViewproSerialBridge::_writePacket(const QByteArray &packet, const QString &label)
{
    if (!_serial.isOpen()) {
        _setStatus(tr("Viewpro bridge is not connected"));
        return false;
    }

    const qint64 written = _serial.write(packet);
    if (written != packet.size()) {
        _setStatus(tr("Failed to write %1 command").arg(label));
        return false;
    }

    if (!_serial.waitForBytesWritten(100)) {
        _setStatus(tr("Timed out sending %1 command").arg(label));
        return false;
    }

    qCDebug(ViewproSerialBridgeLog) << "Sent command" << label << "bytes" << packet.toHex(' ');
    _setStatus(tr("Sent %1 via %2 @ %3").arg(label, _portName).arg(_baudRate));
    return true;
}

QByteArray ViewproSerialBridge::_packetFromHex(const char *hex)
{
    return QByteArray::fromHex(hex);
}

ViewproSerialBridge::CommandSpec ViewproSerialBridge::_commandSpec(const QString &command)
{
    if (command == QStringLiteral("yaw-left")) {
        return { _packetFromHex(kYawLeftPacket), _packetFromHex(kStopTurnPacket), 180 };
    }
    if (command == QStringLiteral("yaw-right")) {
        return { _packetFromHex(kYawRightPacket), _packetFromHex(kStopTurnPacket), 180 };
    }
    if (command == QStringLiteral("pitch-up")) {
        return { _packetFromHex(kPitchUpPacket), _packetFromHex(kStopTurnPacket), 180 };
    }
    if (command == QStringLiteral("pitch-down")) {
        return { _packetFromHex(kPitchDownPacket), _packetFromHex(kStopTurnPacket), 180 };
    }
    if (command == QStringLiteral("zoom-in")) {
        return { _packetFromHex(kZoomInPacket), _packetFromHex(kZoomStopPacket), 220 };
    }
    if (command == QStringLiteral("zoom-out")) {
        return { _packetFromHex(kZoomOutPacket), _packetFromHex(kZoomStopPacket), 220 };
    }
    if (command == QStringLiteral("center")) {
        return { _packetFromHex(kCenterPacket), {}, 0 };
    }
    if (command == QStringLiteral("stop")) {
        return { _packetFromHex(kStopTurnPacket), {}, 0 };
    }
    if (command == QStringLiteral("zoom-stop")) {
        return { _packetFromHex(kZoomStopPacket), {}, 0 };
    }

    return {};
}

void ViewproSerialBridge::_setStatus(const QString &status)
{
    if (_status == status) {
        return;
    }

    _status = status;
    emit statusChanged();
}
