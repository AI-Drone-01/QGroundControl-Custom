#include "CustomPlugin.h"
#include "ViewproSerialBridge.h"
#include "QmlComponentInfo.h"
#include "QGCLoggingCategory.h"
#include "QGCPalette.h"
#include "QGCMAVLink.h"
#include "AppSettings.h"

#include <algorithm>
#include <QtCore/QApplicationStatic>
#include <QtCore/QDateTime>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QRegularExpression>
#include <QtCore/QSettings>
#include <QtCore/QStandardPaths>
#include <QtCore/QTextStream>
#include <QtQuick/QQuickItem>
#include <QtQuick/QQuickWindow>
#include <QtQml/QQmlComponent>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/QQmlFile>
#include <QtQml/QQmlContext>

QGC_LOGGING_CATEGORY(CustomLog, "Custom.CustomPlugin")

Q_APPLICATION_STATIC(CustomPlugin, _customPluginInstance);

namespace {

static constexpr const char *kCustomSettingsGroup = "CustomBuild";
static constexpr const char *kOperatorNameKey = "OperatorName";
static constexpr const char *kAdminModeKey = "AdminMode";
static constexpr const char *kCameraProtocolKey = "CameraProtocol";
static constexpr const char *kCameraPortKey = "CameraPort";
static constexpr const char *kCameraBaudRateKey = "CameraBaudRate";
static constexpr const char *kUserPassword = "operator123";
static constexpr const char *kAdminPassword = "admin123";
static constexpr const char *kMockCameraProtocol = "Mock Camera";

} // namespace

CustomFlyViewOptions::CustomFlyViewOptions(CustomOptions* options, QObject* parent)
    : QGCFlyViewOptions(options, parent)
{
    qCDebug(CustomLog) << this;
}

CustomOptions::CustomOptions(CustomPlugin *plugin, QObject *parent)
    : QGCOptions(parent)
    , _plugin(plugin)
    , _flyViewOptions(new CustomFlyViewOptions(this, this))
{
    Q_CHECK_PTR(_plugin);
}

QUrl CustomOptions::preFlightChecklistUrl() const
{
    return QUrl::fromUserInput(QStringLiteral("qrc:/Custom/qml/QGroundControl/FlyView/CustomPreFlightCheckList.qml"));
}

/*===========================================================================*/

CustomPlugin::CustomPlugin(QObject *parent)
    : QGCCorePlugin(parent)
    , _options(new CustomOptions(this, this))
{
    qCDebug(CustomLog) << this;

    QSettings settings;
    settings.beginGroup(QLatin1String(kCustomSettingsGroup));
    _operatorName = settings.value(QLatin1String(kOperatorNameKey), tr("Operator 1")).toString().trimmed();
    if (_operatorName.isEmpty()) {
        _operatorName = tr("Operator 1");
    }
    _adminMode = settings.value(QLatin1String(kAdminModeKey), false).toBool();
    _cameraProtocol = settings.value(QLatin1String(kCameraProtocolKey), tr("Viewlink Serial")).toString().trimmed();
    if (_cameraProtocol.isEmpty()) {
        _cameraProtocol = tr("Viewlink Serial");
    }
    _cameraPort = settings.value(QLatin1String(kCameraPortKey), QStringLiteral("/dev/ttyUSB0")).toString().trimmed();
    if (_cameraPort.isEmpty()) {
        _cameraPort = QStringLiteral("/dev/ttyUSB0");
    }
    _cameraBaudRate = settings.value(QLatin1String(kCameraBaudRateKey), 115200).toInt();
    settings.endGroup();

    _updateOperatorDataRoot();
    _authStatus = tr("Sign in to unlock the operator console.");
    _viewproBridge = new ViewproSerialBridge(this);
    _viewproBridge->configure(_cameraPort, _cameraBaudRate);
    _cameraControlStatus = _viewproBridge->status();
    connect(_viewproBridge, &ViewproSerialBridge::statusChanged, this, [this]() {
        _cameraControlStatus = _viewproBridge->status();
        emit cameraControlStatusChanged();
    });
    connect(_viewproBridge, &ViewproSerialBridge::connectedChanged, this, &CustomPlugin::cameraBridgeConnectedChanged);
    _showAdvancedUI = false;
    _adminMode = false;
    (void) connect(this, &QGCCorePlugin::showAdvancedUIChanged, this, &CustomPlugin::_advancedChanged);
}

QGCCorePlugin *CustomPlugin::instance()
{
    return _customPluginInstance();
}

void CustomPlugin::cleanup()
{
    if (_qmlEngine) {
        _qmlEngine->removeUrlInterceptor(_selector);
    }

    delete _selector;
}

void CustomPlugin::_advancedChanged(bool changed)
{
    // Firmware Upgrade page is only show in Advanced mode
    if (_adminMode != changed) {
        _adminMode = changed;
        _saveOperatorSession();
        emit operatorRoleChanged();
        emit adminModeChanged(_adminMode);
    }

    emit _options->showFirmwareUpgradeChanged(changed);
}

bool CustomPlugin::overrideSettingsGroupVisibility(const QString &name)
{
    if (_adminMode) {
        return true;
    }

    static const QStringList hiddenGroups = {
        QStringLiteral("ADSBVehicleManager"),
        QStringLiteral("APMMavlinkStreamRate"),
        QStringLiteral("AutoConnect"),
        QStringLiteral("FirmwareUpgrade"),
        QStringLiteral("FlightMode"),
        QStringLiteral("Mavlink"),
        QStringLiteral("MavlinkActions"),
        QStringLiteral("NTRIP"),
        QStringLiteral("RemoteID"),
        QStringLiteral("RTK"),
        QStringLiteral("Viewer3D"),
    };

    return !hiddenGroups.contains(name);
}

void CustomPlugin::_addSettingsEntry(const QString &title, const char *qmlFile, const char *iconFile)
{
    Q_CHECK_PTR(qmlFile);
    // 'this' instance will take ownership on the QmlComponentInfo instance
    _customSettingsList.append(QVariant::fromValue(
        new QmlComponentInfo(
            title,
            QUrl::fromUserInput(qmlFile),
            !iconFile ? QUrl() : QUrl::fromUserInput(iconFile),
            this)
        )
    );
}

void CustomPlugin::adjustSettingMetaData(const QString& settingsGroup, FactMetaData& metaData, bool &userVisible)
{
    QGCCorePlugin::adjustSettingMetaData(settingsGroup, metaData, userVisible);

    if (settingsGroup == AppSettings::settingsGroup) {
        // This tells QGC than when you are creating Plans while not connected to a vehicle
        // the specific firmware/vehicle the plan is for.
        if (metaData.name() == AppSettings::offlineEditingFirmwareClassName) {
            metaData.setRawDefaultValue(QGCMAVLink::FirmwareClassPX4);
            userVisible = false;
            return;
        } else if (metaData.name() == AppSettings::offlineEditingVehicleClassName) {
            metaData.setRawDefaultValue(QGCMAVLink::VehicleClassMultiRotor);
            userVisible = false;
            return;
        }
    }
}

void CustomPlugin::paletteOverride(const QString &colorName, QGCPalette::PaletteColorInfo_t& colorInfo)
{
    if (colorName == QStringLiteral("window")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#212529");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#ffffff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#f8f9fa");
    } else if (colorName == QStringLiteral("windowShade")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#343a40");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#343a40");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#f1f3f5");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#d9d9d9");
    } else if (colorName == QStringLiteral("windowShadeDark")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#1a1c1f");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#1a1c1f");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#e9ecef");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#bdbdbd");
    } else if (colorName == QStringLiteral("text")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#777c89");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#9d9d9d");
    } else if (colorName == QStringLiteral("warningText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#e03131");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#e03131");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#cc0808");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#cc0808");
    } else if (colorName == QStringLiteral("button")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#495057");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#495057");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#ffffff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#ffffff");
    } else if (colorName == QStringLiteral("buttonText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#777c89");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#9d9d9d");
    } else if (colorName == QStringLiteral("buttonHighlight")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#07916d");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#495057");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#aeebd0");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#e4e4e4");
    } else if (colorName == QStringLiteral("buttonHighlightText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#777c89");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#2c2c2c");
    } else if (colorName == QStringLiteral("primaryButton")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#12b886");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#495057");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#aeebd0");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("primaryButtonText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#ffffff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#cad0d0");
    } else if (colorName == QStringLiteral("textField")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#212529");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#495057");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#f1f3f5");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#ffffff");
    } else if (colorName == QStringLiteral("textFieldText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#777c89");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#808080");
    } else if (colorName == QStringLiteral("mapButton")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#000000");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#585858");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("mapButtonHighlight")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#07916d");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#585858");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#be781c");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("mapIndicator")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#9dda4f");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#585858");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#be781c");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("mapIndicatorChild")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#527942");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#585858");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#766043");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("colorGreen")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#27bf89");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#0ca678");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#009431");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#009431");
    } else if (colorName == QStringLiteral("colorOrange")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#f7b24a");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#f6921e");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#b95604");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#b95604");
    } else if (colorName == QStringLiteral("colorRed")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#e1544c");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#e03131");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#ed3939");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#ed3939");
    } else if (colorName == QStringLiteral("colorGrey")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#8b90a0");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#8b90a0");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#808080");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#808080");
    } else if (colorName == QStringLiteral("colorBlue")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#228be6");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#228be6");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#1a72ff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#1a72ff");
    } else if (colorName == QStringLiteral("alertBackground")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#d4b106");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#d4b106");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#fffb8f");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#b45d48");
    } else if (colorName == QStringLiteral("alertBorder")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#876800");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#876800");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#808080");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#808080");
    } else if (colorName == QStringLiteral("alertText")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#000000");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#fff9ed");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#fff9ed");
    } else if (colorName == QStringLiteral("missionItemEditor")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#212529");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#0b1420");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#ffffff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#585858");
    } else if (colorName == QStringLiteral("hoverColor")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#07916d");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#33c494");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#aeebd0");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#464f5a");
    } else if (colorName == QStringLiteral("mapWidgetBorderLight")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#ffffff");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#ffffff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#f1f3f5");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#ffffff");
    } else if (colorName == QStringLiteral("mapWidgetBorderDark")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#000000");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#000000");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#212529");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#000000");
    } else if (colorName == QStringLiteral("brandingPurple")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#4a2c6d");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#4a2c6d");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#4a2c6d");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#4a2c6d");
    } else if (colorName == QStringLiteral("brandingBlue")) {
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupEnabled]   = QColor("#6045c5");
        colorInfo[QGCPalette::Dark][QGCPalette::ColorGroupDisabled]  = QColor("#48d6ff");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupEnabled]  = QColor("#6045c5");
        colorInfo[QGCPalette::Light][QGCPalette::ColorGroupDisabled] = QColor("#48d6ff");
    }
}

QQmlApplicationEngine* CustomPlugin::createQmlApplicationEngine(QObject* parent)
{
    _qmlEngine = QGCCorePlugin::createQmlApplicationEngine(parent);
    _qmlEngine->rootContext()->setContextProperty(QStringLiteral("customPlugin"), this);
    _qmlEngine->addImportPath("qrc:/qml/Custom/Widgets");
    // TODO: Investigate _qmlEngine->setExtraSelectors({"custom"})

    _selector = new CustomOverrideInterceptor();
    _qmlEngine->addUrlInterceptor(_selector);

    return _qmlEngine;
}

void CustomPlugin::createRootWindow(QQmlApplicationEngine *qmlEngine)
{
    QGCCorePlugin::createRootWindow(qmlEngine);

    const QList<QObject *> rootObjects = qmlEngine->rootObjects();
    if (rootObjects.isEmpty()) {
        qCWarning(CustomLog) << "No root objects available for login overlay";
        return;
    }

    auto *window = qobject_cast<QQuickWindow *>(rootObjects.first());
    if (!window || !window->contentItem()) {
        qCWarning(CustomLog) << "Root object is not a QQuickWindow";
        return;
    }

    QQmlComponent component(qmlEngine, QUrl(QStringLiteral("qrc:/Custom/qml/QGroundControl/CustomLoginOverlay.qml")));
    if (component.isError()) {
        qCWarning(CustomLog) << component.errors();
        return;
    }

    QObject *overlayObject = component.createWithInitialProperties({
        { QStringLiteral("overlayParent"), QVariant::fromValue(window->contentItem()) },
        { QStringLiteral("mainWindow"), QVariant::fromValue(window) },
    });
    if (!overlayObject) {
        qCWarning(CustomLog) << "Failed to create login overlay";
    }
}

QString CustomPlugin::showAdvancedUIMessage() const
{
    return tr("Admin mode exposes comm links, telemetry routing, Remote ID, "
              "and other advanced vehicle controls. Enable it only for trusted operators.");
}

QString CustomPlugin::operatorRole() const
{
    return _adminMode ? tr("Admin") : tr("User");
}

bool CustomPlugin::cameraBridgeConnected() const
{
    if (mockCameraMode()) {
        return _mockCameraConnected;
    }

    return _viewproBridge && _viewproBridge->connected();
}

bool CustomPlugin::mockCameraMode() const
{
    return _cameraProtocol == QLatin1String(kMockCameraProtocol);
}

bool CustomPlugin::login(const QString &username, const QString &password, bool adminRequested)
{
    const QString trimmedName = username.trimmed();
    if (trimmedName.isEmpty()) {
        _authStatus = tr("Enter operator name.");
        emit authStatusChanged();
        return false;
    }

    const QString expectedPassword = adminRequested
        ? QString::fromLatin1(kAdminPassword)
        : QString::fromLatin1(kUserPassword);

    if (password != expectedPassword) {
        _authStatus = adminRequested
            ? tr("Admin password is incorrect.")
            : tr("Operator password is incorrect.");
        emit authStatusChanged();
        return false;
    }

    setOperatorName(trimmedName);
    _beginOperatorSession(adminRequested);
    if (adminRequested) {
        activateAdminMode();
    } else {
        activateOperatorMode();
    }

    _loggedIn = true;
    _authStatus = tr("%1 session unlocked.").arg(operatorRole());
    _appendSessionLog(QStringLiteral("session"), tr("Unlocked %1 session").arg(operatorRole()));
    emit loggedInChanged(true);
    emit authStatusChanged();
    return true;
}

void CustomPlugin::logout()
{
    if (!_loggedIn && !_adminMode && !_showAdvancedUI) {
        _authStatus = tr("Session locked.");
        emit authStatusChanged();
        return;
    }

    _loggedIn = false;
    _mockCameraConnected = false;
    _adminMode = false;
    _showAdvancedUI = false;
    _authStatus = tr("Session locked.");
    _appendSessionLog(QStringLiteral("session"), tr("Session locked"));
    _saveOperatorSession();
    emit operatorRoleChanged();
    emit adminModeChanged(false);
    emit showAdvancedUIChanged(false);
    emit loggedInChanged(false);
    emit authStatusChanged();
}

bool CustomPlugin::startNewSession()
{
    if (!_loggedIn) {
        _authStatus = tr("Sign in before starting a new session.");
        emit authStatusChanged();
        return false;
    }

    _beginOperatorSession(_adminMode);
    _appendSessionLog(QStringLiteral("session"), tr("Started a fresh operator session"));
    return true;
}

bool CustomPlugin::connectCameraBridge()
{
    if (!_loggedIn) {
        _cameraControlStatus = tr("Sign in before connecting payload controls.");
        emit cameraControlStatusChanged();
        return false;
    }

    if (mockCameraMode()) {
        _mockCameraConnected = true;
        _cameraControlStatus = tr("Mock camera connected");
        _appendSessionLog(QStringLiteral("camera"), tr("Mock camera connected"));
        emit cameraBridgeConnectedChanged(true);
        emit cameraControlStatusChanged();
        return true;
    }

    if (!_viewproBridge) {
        return false;
    }

    _viewproBridge->configure(_cameraPort, _cameraBaudRate);
    const bool ok = _viewproBridge->connectBridge();
    _cameraControlStatus = _viewproBridge->status();
    if (ok) {
        _appendSessionLog(QStringLiteral("camera"), tr("Connected payload bridge to %1 @ %2").arg(_cameraPort).arg(_cameraBaudRate));
    }
    emit cameraControlStatusChanged();
    return ok;
}

void CustomPlugin::disconnectCameraBridge()
{
    if (mockCameraMode()) {
        const bool wasConnected = _mockCameraConnected;
        _mockCameraConnected = false;
        _cameraControlStatus = tr("Mock camera disconnected");
        if (wasConnected) {
            _appendSessionLog(QStringLiteral("camera"), tr("Mock camera disconnected"));
            emit cameraBridgeConnectedChanged(false);
        }
        emit cameraControlStatusChanged();
        return;
    }

    if (!_viewproBridge) {
        return;
    }

    _viewproBridge->disconnectBridge();
    _cameraControlStatus = _viewproBridge->status();
    _appendSessionLog(QStringLiteral("camera"), tr("Disconnected payload bridge"));
    emit cameraControlStatusChanged();
}

void CustomPlugin::setOperatorName(const QString &name)
{
    const QString trimmedName = name.trimmed();
    const QString nextName = trimmedName.isEmpty() ? tr("Operator 1") : trimmedName;

    if (_operatorName == nextName) {
        return;
    }

    _operatorName = nextName;
    _updateOperatorDataRoot();
    _saveOperatorSession();
    emit operatorNameChanged();
    emit operatorDataRootChanged();
}

void CustomPlugin::activateOperatorMode()
{
    if (_adminMode) {
        _adminMode = false;
        emit operatorRoleChanged();
        emit adminModeChanged(false);
    }

    if (_showAdvancedUI != false) {
        _showAdvancedUI = false;
        emit showAdvancedUIChanged(false);
    } else {
        _advancedChanged(false);
    }
}

void CustomPlugin::activateAdminMode()
{
    if (!_adminMode) {
        _adminMode = true;
        emit operatorRoleChanged();
        emit adminModeChanged(true);
    }

    if (_showAdvancedUI != true) {
        _showAdvancedUI = true;
        emit showAdvancedUIChanged(true);
    } else {
        _advancedChanged(true);
    }
}

void CustomPlugin::triggerCameraCommand(const QString &command)
{
    const QString trimmedCommand = command.trimmed();
    if (trimmedCommand.isEmpty()) {
        return;
    }

    if (!_loggedIn) {
        _cameraControlStatus = tr("Sign in before sending camera commands.");
        emit cameraControlStatusChanged();
        return;
    }

    if (mockCameraMode()) {
        if (!_mockCameraConnected) {
            _cameraControlStatus = tr("Connect mock camera first");
        } else {
            _cameraControlStatus = tr("Mock camera accepted %1").arg(trimmedCommand);
            _appendSessionLog(QStringLiteral("camera"), tr("Mock command: %1").arg(trimmedCommand));
        }
        emit cameraControlStatusChanged();
        return;
    }

    if (_viewproBridge) {
        _viewproBridge->configure(_cameraPort, _cameraBaudRate);
        const bool ok = _viewproBridge->sendCommand(trimmedCommand);
        _cameraControlStatus = ok
            ? _viewproBridge->status()
            : tr("Failed to send %1").arg(trimmedCommand);
        if (ok) {
            _appendSessionLog(QStringLiteral("camera"), tr("Sent command: %1").arg(trimmedCommand));
        }
    } else {
        _cameraControlStatus = tr("Viewpro bridge unavailable");
    }
    emit cameraControlStatusChanged();
}

void CustomPlugin::setCameraProtocol(const QString &protocol)
{
    const QString trimmedProtocol = protocol.trimmed();
    const QString nextProtocol = trimmedProtocol.isEmpty() ? tr("Viewlink Serial") : trimmedProtocol;

    if (_cameraProtocol == nextProtocol) {
        return;
    }

    const bool oldMockMode = mockCameraMode();
    _cameraProtocol = nextProtocol;
    if (!oldMockMode && mockCameraMode() && _viewproBridge && _viewproBridge->connected()) {
        _viewproBridge->disconnectBridge();
        emit cameraBridgeConnectedChanged(false);
    }
    if (oldMockMode && !mockCameraMode() && _mockCameraConnected) {
        _mockCameraConnected = false;
        emit cameraBridgeConnectedChanged(false);
    }
    if (_viewproBridge) {
        _viewproBridge->configure(_cameraPort, _cameraBaudRate);
    }
    _appendSessionLog(QStringLiteral("camera"), tr("Camera protocol set to %1").arg(_cameraProtocol));
    _saveOperatorSession();
    emit cameraProtocolChanged();
}

void CustomPlugin::setCameraPort(const QString &port)
{
    const QString trimmedPort = port.trimmed();
    const QString nextPort = trimmedPort.isEmpty() ? QStringLiteral("/dev/ttyUSB0") : trimmedPort;

    if (_cameraPort == nextPort) {
        return;
    }

    _cameraPort = nextPort;
    if (_viewproBridge) {
        _viewproBridge->configure(_cameraPort, _cameraBaudRate);
    }
    _appendSessionLog(QStringLiteral("camera"), tr("Camera port set to %1").arg(_cameraPort));
    _saveOperatorSession();
    emit cameraPortChanged();
}

void CustomPlugin::setCameraBaudRate(int baudRate)
{
    const int boundedBaudRate = std::clamp(baudRate, 1200, 3000000);
    if (_cameraBaudRate == boundedBaudRate) {
        return;
    }

    _cameraBaudRate = boundedBaudRate;
    if (_viewproBridge) {
        _viewproBridge->configure(_cameraPort, _cameraBaudRate);
    }
    _appendSessionLog(QStringLiteral("camera"), tr("Camera baud rate set to %1").arg(_cameraBaudRate));
    _saveOperatorSession();
    emit cameraBaudRateChanged();
}

void CustomPlugin::_saveOperatorSession() const
{
    QSettings settings;
    settings.beginGroup(QLatin1String(kCustomSettingsGroup));
    settings.setValue(QLatin1String(kOperatorNameKey), _operatorName);
    settings.setValue(QLatin1String(kAdminModeKey), _adminMode);
    settings.setValue(QLatin1String(kCameraProtocolKey), _cameraProtocol);
    settings.setValue(QLatin1String(kCameraPortKey), _cameraPort);
    settings.setValue(QLatin1String(kCameraBaudRateKey), _cameraBaudRate);
    settings.endGroup();
}

void CustomPlugin::_updateOperatorDataRoot()
{
    const QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString safeOperator = _sanitizePathSegment(_operatorName);
    _operatorDataRoot = appDataDir.isEmpty()
        ? QDir::homePath() + QStringLiteral("/FlyLogs/") + safeOperator
        : QDir(appDataDir).filePath(QStringLiteral("FlyLogs/%1").arg(safeOperator));
}

void CustomPlugin::_beginOperatorSession(bool adminRequested)
{
    QDir rootDir(_operatorDataRoot);
    if (!rootDir.exists()) {
        rootDir.mkpath(QStringLiteral("."));
    }
    rootDir.mkpath(QStringLiteral("sessions"));

    const QString sessionName = QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    _operatorSessionPath = rootDir.filePath(QStringLiteral("sessions/%1").arg(sessionName));
    QDir().mkpath(_operatorSessionPath);
    emit operatorSessionPathChanged();
    _writeSessionMetadata(adminRequested ? tr("Admin") : tr("User"));
    _appendSessionLog(QStringLiteral("session"), adminRequested ? tr("Admin login requested") : tr("User login requested"));
}

void CustomPlugin::_appendSessionLog(const QString &category, const QString &message)
{
    if (_operatorSessionPath.isEmpty()) {
        return;
    }

    QFile logFile(QDir(_operatorSessionPath).filePath(QStringLiteral("events.log")));
    if (!logFile.open(QIODevice::Append | QIODevice::Text)) {
        qCWarning(CustomLog) << "Failed to open session log" << logFile.fileName();
        return;
    }

    QTextStream stream(&logFile);
    stream << QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs) << " [" << category << "] " << message << "\n";
}

void CustomPlugin::_writeSessionMetadata(const QString &roleLabel) const
{
    if (_operatorSessionPath.isEmpty()) {
        return;
    }

    QFile metadataFile(QDir(_operatorSessionPath).filePath(QStringLiteral("session.json")));
    if (!metadataFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qCWarning(CustomLog) << "Failed to write session metadata" << metadataFile.fileName();
        return;
    }

    QJsonObject object{
        { QStringLiteral("operatorName"), _operatorName },
        { QStringLiteral("role"), roleLabel },
        { QStringLiteral("cameraProtocol"), _cameraProtocol },
        { QStringLiteral("cameraPort"), _cameraPort },
        { QStringLiteral("cameraBaudRate"), _cameraBaudRate },
        { QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate) },
    };

    metadataFile.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
}

QString CustomPlugin::_sanitizePathSegment(const QString &value)
{
    QString sanitized = value.simplified();
    sanitized.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9._-]+")), QStringLiteral("_"));
    return sanitized.isEmpty() ? QStringLiteral("Operator_1") : sanitized;
}

/*===========================================================================*/

CustomOverrideInterceptor::CustomOverrideInterceptor()
    : QQmlAbstractUrlInterceptor()
{

}

QUrl CustomOverrideInterceptor::intercept(const QUrl &url, QQmlAbstractUrlInterceptor::DataType type)
{
    switch (type) {
    case QQmlAbstractUrlInterceptor::QmlFile:
    case QQmlAbstractUrlInterceptor::UrlString:
        if (url.scheme() == QStringLiteral("qrc")) {
            const QString origPath = url.path();
            const QString overrideRes = QStringLiteral(":/Custom%1").arg(origPath);
            if (QFile::exists(overrideRes)) {
                const QString relPath = overrideRes.mid(2);
                QUrl result;
                result.setScheme(QStringLiteral("qrc"));
                result.setPath('/' + relPath);
                return result;
            }
        }
        break;
    default:
        break;
    }

    return url;
}
