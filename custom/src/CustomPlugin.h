#pragma once

#include <QtCore/QTranslator>
#include <QtQml/QQmlAbstractUrlInterceptor>

#include "QGCCorePlugin.h"
#include "QGCOptions.h"

class CustomOptions;
class CustomPlugin;
class CustomSettings;
class QQmlApplicationEngine;
class ViewproSerialBridge;

Q_DECLARE_LOGGING_CATEGORY(CustomLog)

class CustomFlyViewOptions : public QGCFlyViewOptions
{
    Q_OBJECT

public:
    explicit CustomFlyViewOptions(CustomOptions *options, QObject *parent = nullptr);

    // Overrides from CustomFlyViewOptions

    /// This custom build has it's own custom instrument panel. Don't show regular one.
    bool showInstrumentPanel() const final { return false; }
    /// This custom build does not support conecting multiple vehicles to it.
    /// This in turn simplifies various parts of the QGC ui.
    bool showMultiVehicleList() const final { return false; }
};

/*===========================================================================*/

class CustomOptions : public QGCOptions
{
    Q_OBJECT

public:
    explicit CustomOptions(CustomPlugin *plugin, QObject *parent = nullptr);

    // Overrides from QGCOptions

    /// Firmware upgrade page is only shown in Advanced Mode.
    bool showFirmwareUpgrade() const final { return _plugin->showAdvancedUI(); }
    QGCFlyViewOptions *flyViewOptions() const final { return _flyViewOptions; }
    QUrl preFlightChecklistUrl() const final;

private:
    QGCCorePlugin *_plugin = nullptr;
    CustomFlyViewOptions *_flyViewOptions = nullptr;
};

/*===========================================================================*/

class CustomPlugin : public QGCCorePlugin
{
    Q_OBJECT
    Q_PROPERTY(QString operatorName READ operatorName WRITE setOperatorName NOTIFY operatorNameChanged)
    Q_PROPERTY(QString operatorRole READ operatorRole NOTIFY operatorRoleChanged)
    Q_PROPERTY(bool adminMode READ adminMode NOTIFY adminModeChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY loggedInChanged)
    Q_PROPERTY(QString authStatus READ authStatus NOTIFY authStatusChanged)
    Q_PROPERTY(bool cameraBridgeConnected READ cameraBridgeConnected NOTIFY cameraBridgeConnectedChanged)
    Q_PROPERTY(bool mockCameraMode READ mockCameraMode NOTIFY cameraProtocolChanged)
    Q_PROPERTY(QString cameraControlStatus READ cameraControlStatus NOTIFY cameraControlStatusChanged)
    Q_PROPERTY(QString cameraProtocol READ cameraProtocol WRITE setCameraProtocol NOTIFY cameraProtocolChanged)
    Q_PROPERTY(QString cameraPort READ cameraPort WRITE setCameraPort NOTIFY cameraPortChanged)
    Q_PROPERTY(int cameraBaudRate READ cameraBaudRate WRITE setCameraBaudRate NOTIFY cameraBaudRateChanged)
    Q_PROPERTY(QString operatorDataRoot READ operatorDataRoot NOTIFY operatorDataRootChanged)
    Q_PROPERTY(QString operatorSessionPath READ operatorSessionPath NOTIFY operatorSessionPathChanged)

public:
    explicit CustomPlugin(QObject *parent = nullptr);

    static QGCCorePlugin *instance();

    // Overrides from QGCCorePlugin

    void cleanup() final;
    QGCOptions *options() final { return _options; }
    /// This allows you to override/hide QGC Application settings
    bool overrideSettingsGroupVisibility(const QString &name) final;
    void adjustSettingMetaData(const QString &settingsGroup, FactMetaData &metaData, bool &userVisible) final;
    /// This modifies QGC colors palette to match possible custom corporate branding
    void paletteOverride(const QString &colorName, QGCPalette::PaletteColorInfo_t &colorInfo) final;
    /// We override this so we can get access to QQmlApplicationEngine and use it to register our qml module
    QQmlApplicationEngine *createQmlApplicationEngine(QObject *parent) final;
    void createRootWindow(QQmlApplicationEngine *qmlEngine) final;
    QString showAdvancedUIMessage() const final;

    QString operatorName() const { return _operatorName; }
    QString operatorRole() const;
    bool adminMode() const { return _adminMode; }
    bool loggedIn() const { return _loggedIn; }
    QString authStatus() const { return _authStatus; }
    bool cameraBridgeConnected() const;
    bool mockCameraMode() const;
    QString cameraControlStatus() const { return _cameraControlStatus; }
    QString cameraProtocol() const { return _cameraProtocol; }
    QString cameraPort() const { return _cameraPort; }
    int cameraBaudRate() const { return _cameraBaudRate; }
    QString operatorDataRoot() const { return _operatorDataRoot; }
    QString operatorSessionPath() const { return _operatorSessionPath; }

    Q_INVOKABLE void setOperatorName(const QString &name);
    Q_INVOKABLE bool login(const QString &username, const QString &password, bool adminRequested);
    Q_INVOKABLE void logout();
    Q_INVOKABLE bool startNewSession();
    Q_INVOKABLE bool connectCameraBridge();
    Q_INVOKABLE void disconnectCameraBridge();
    Q_INVOKABLE void activateOperatorMode();
    Q_INVOKABLE void activateAdminMode();
    Q_INVOKABLE void triggerCameraCommand(const QString &command);
    Q_INVOKABLE void setCameraProtocol(const QString &protocol);
    Q_INVOKABLE void setCameraPort(const QString &port);
    Q_INVOKABLE void setCameraBaudRate(int baudRate);

signals:
    void operatorNameChanged();
    void operatorRoleChanged();
    void adminModeChanged(bool adminMode);
    void loggedInChanged(bool loggedIn);
    void authStatusChanged();
    void cameraBridgeConnectedChanged(bool connected);
    void cameraControlStatusChanged();
    void cameraProtocolChanged();
    void cameraPortChanged();
    void cameraBaudRateChanged();
    void operatorDataRootChanged();
    void operatorSessionPathChanged();

private slots:
    void _advancedChanged(bool advanced);

private:
    void _addSettingsEntry(const QString& title, const char* qmlFile, const char* iconFile = nullptr);
    void _saveOperatorSession() const;
    void _updateOperatorDataRoot();
    void _beginOperatorSession(bool adminRequested);
    void _appendSessionLog(const QString &category, const QString &message);
    void _writeSessionMetadata(const QString &roleLabel) const;
    static QString _sanitizePathSegment(const QString &value);

    CustomOptions *_options = nullptr;
    QQmlApplicationEngine *_qmlEngine = nullptr;
    class CustomOverrideInterceptor *_selector = nullptr;
    ViewproSerialBridge *_viewproBridge = nullptr;
    QString _operatorName;
    QString _authStatus;
    QString _cameraControlStatus;
    QString _cameraProtocol;
    QString _cameraPort;
    QString _operatorDataRoot;
    QString _operatorSessionPath;
    int _cameraBaudRate = 115200;
    bool _loggedIn = false;
    bool _mockCameraConnected = false;
    bool _adminMode = false;
    QVariantList _customSettingsList; // Not to be mixed up with QGCCorePlugin implementation
};

/*===========================================================================*/

class CustomOverrideInterceptor : public QQmlAbstractUrlInterceptor
{
public:
    CustomOverrideInterceptor();

    QUrl intercept(const QUrl &url, QQmlAbstractUrlInterceptor::DataType type) final;
};
