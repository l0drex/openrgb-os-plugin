// SPDX-License-Identifier: GPL-2.0-or-later

#include "SystemSyncPlugin.h"

#include <algorithm>

#include <QVBoxLayout>

#include "options/SyncOptions.h"
#include "ui/SyncPage.h"

namespace
{
    const char* const PLUGIN_NAME   = "System Sync";
    const char* const SETTINGS_KEY  = "SystemSyncPlugin";

    // Values of the log level enum in OpenRGB's LogManager.h, which is not part of the plugin API
    const unsigned int LOG_LEVEL_WARNING    = 2;
    const unsigned int LOG_LEVEL_INFO       = 3;

    // Likewise, from ResourceManagerCallback.h
    const unsigned int UPDATE_DETECTION_COMPLETE    = 2;
    const unsigned int UPDATE_DEVICE_LIST           = 5;

    const int DEVICES_CHANGED_DELAY_MS              = 500;

    /// OpenRGB has no IDs for devices. Like it does for profiles, ignore the parts of the location
    /// that change between restarts.
    QString deviceId(RGBControllerInterface* controller)
    {
        QString location = QString::fromStdString(controller->GetLocation());

        if(location.startsWith(QLatin1String("HID: ")))
        {
            location.clear();
        }
        else if(location.startsWith(QLatin1String("I2C: ")))
        {
            location = location.section(QStringLiteral(", "), -1);
        }

        return QStringList({QString::fromStdString(controller->GetName()),
                            QString::fromStdString(controller->GetSerial()),
                            location}).join(QLatin1Char('|'));
    }
}

SystemSyncPlugin::SystemSyncPlugin()
{
    m_devicesTimer.setSingleShot(true);
    m_devicesTimer.setInterval(DEVICES_CHANGED_DELAY_MS);
    connect(&m_devicesTimer, &QTimer::timeout, this, &SystemSyncPlugin::handleDevicesChanged);
}

SystemSyncPlugin::~SystemSyncPlugin()
{
    Unload();
}

OpenRGBPluginInfo SystemSyncPlugin::GetPluginInfo()
{
    OpenRGBPluginInfo info;

    info.Name               = PLUGIN_NAME;
    info.Description        = "Sync the RGB devices with the system";
    info.Version            = PLUGIN_VERSION;
    info.Commit             = GIT_COMMIT_ID;
    info.URL                = PLUGIN_URL;
    info.Location           = OPENRGB_PLUGIN_LOCATION_TOP;
    info.Label              = PLUGIN_NAME;
    info.ProtocolVersion    = 0;

    return info;
}

unsigned int SystemSyncPlugin::GetPluginAPIVersion()
{
    return OPENRGB_PLUGIN_API_VERSION;
}

void SystemSyncPlugin::Load(OpenRGBPluginAPIInterface* plugin_api_ptr)
{
    m_api           = plugin_api_ptr;
    m_knownProfiles = profiles();
    m_options       = createSyncOptions(*this);
    m_chooser       = std::make_unique<ProfileChooser>(static_cast<RGBActions&>(*this));

    const nlohmann::json settings = m_api->GetSettings(SETTINGS_KEY);

    for(const std::unique_ptr<SyncOption>& option : m_options)
    {
        const std::string id = option->id().toStdString();

        if(settings.is_object() && settings.contains(id))
        {
            option->setSettings(settings[id]);
        }

        connect(option.get(), &SyncOption::settingsChanged, this, &SystemSyncPlugin::saveSettings);
        m_chooser->add(option.get());
    }

    // OpenRGB loads its own startup or resume profile right after loading the plugins.
    // Start afterwards, so that the synced profile is the one that stays.
    QMetaObject::invokeMethod(this, [this]()
    {
        for(const std::unique_ptr<SyncOption>& option : m_options)
        {
            option->start();
        }
    }, Qt::QueuedConnection);
}

QWidget* SystemSyncPlugin::GetWidget()
{
    // OpenRGB never deletes this widget, not even when it unloads the library.
    // So hand out a plain QWidget without any of our code and delete only the contents in Unload().
    QWidget*        container   = new QWidget();
    QVBoxLayout*    layout      = new QVBoxLayout(container);

    m_page = createSyncPage(m_options);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_page);

    return container;
}

QMenu* SystemSyncPlugin::GetTrayMenu()
{
    return nullptr;
}

void SystemSyncPlugin::Unload()
{
    m_devicesTimer.stop();
    delete m_page;
    m_chooser.reset();
    m_options.clear();
    m_api = nullptr;
}

void SystemSyncPlugin::OnProfileAboutToLoad()
{
}

void SystemSyncPlugin::OnProfileLoad(nlohmann::json)
{
}

nlohmann::json SystemSyncPlugin::OnProfileSave()
{
    return nlohmann::json();
}

unsigned char* SystemSyncPlugin::OnSDKCommand(unsigned int, unsigned char*, unsigned int*)
{
    return nullptr;
}

void SystemSyncPlugin::ProfileManagerUpdated(unsigned int)
{
    // May be called from any thread, and while OpenRGB holds a lock
    QMetaObject::invokeMethod(this, [this]()
    {
        const QStringList current = profiles();

        if(current != m_knownProfiles)
        {
            m_knownProfiles = current;

            for(const std::unique_ptr<SyncOption>& option : m_options)
            {
                option->profilesChanged();
            }
        }
    }, Qt::QueuedConnection);
}

void SystemSyncPlugin::ResourceManagerUpdated(unsigned int update_reason)
{
    if(update_reason != UPDATE_DETECTION_COMPLETE && update_reason != UPDATE_DEVICE_LIST)
    {
        return;
    }

    // May be called from any thread
    QMetaObject::invokeMethod(this, [this, update_reason]()
    {
        m_rescanned |= (update_reason == UPDATE_DETECTION_COMPLETE);
        m_devicesTimer.start();
    }, Qt::QueuedConnection);
}

void SystemSyncPlugin::handleDevicesChanged()
{
    // Wait for the end of a running detection, which sends another update
    if(!m_api || m_api->GetDetectionPercent() < 100)
    {
        return;
    }

    // After a rescan, OpenRGB has loaded its startup profile again.
    // For hotplugged devices, it applies the active profile itself.
    if(m_rescanned)
    {
        m_rescanned = false;
        m_chooser->reload();
    }

    for(const std::unique_ptr<SyncOption>& option : m_options)
    {
        option->devicesChanged();
    }
}

void SystemSyncPlugin::SettingsManagerUpdated(unsigned int)
{
}

QStringList SystemSyncPlugin::profiles() const
{
    QStringList names;

    if(m_api)
    {
        for(const std::string& name : m_api->GetProfileList())
        {
            names << QString::fromStdString(name);
        }
    }

    return names;
}

bool SystemSyncPlugin::loadProfile(const QString& name)
{
    const std::string   profile = name.toStdString();
    const bool          success = m_api->LoadProfile(profile);

    if(success)
    {
        m_api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_INFO, "[%s] Loaded profile %s", PLUGIN_NAME, profile.c_str());

        for(const std::unique_ptr<SyncOption>& option : m_options)
        {
            option->profileLoaded();
        }
    }
    else
    {
        m_api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_WARNING, "[%s] Cannot load profile %s", PLUGIN_NAME, profile.c_str());
    }

    return success;
}

std::vector<Device> SystemSyncPlugin::devices() const
{
    std::vector<Device> devices;

    for(RGBControllerInterface* controller : m_api->GetRGBControllers())
    {
        const Device device = {deviceId(controller), QString::fromStdString(controller->GetDisplayName())};

        // Identical devices without a serial number can only be controlled together
        if(std::find(devices.begin(), devices.end(), device) == devices.end())
        {
            devices.push_back(device);
        }
    }

    return devices;
}

void SystemSyncPlugin::setColor(const QColor& color, const QStringList& devices)
{
    const RGBColor rgb = ToRGBColor(color.red(), color.green(), color.blue());

    for(RGBControllerInterface* controller : m_api->GetRGBControllers())
    {
        if(!devices.contains(deviceId(controller)))
        {
            continue;
        }

        // Selects a mode that shows a static color, if there is one
        controller->SetCustomMode();

        const int mode = controller->GetActiveMode();

        if(mode >= 0 && controller->GetModeColorMode(mode) == MODE_COLORS_MODE_SPECIFIC)
        {
            for(unsigned int i = 0; i < controller->GetModeColorsCount(mode); i++)
            {
                controller->SetModeColor(mode, i, rgb);
            }

            controller->UpdateMode();
        }
        else
        {
            controller->SetAllColors(rgb);
            controller->UpdateLEDs();
        }
    }

    m_api->LogEntry(__FILE__, __LINE__, LOG_LEVEL_INFO, "[%s] Set color %s", PLUGIN_NAME, qPrintable(color.name()));
}

void SystemSyncPlugin::saveSettings()
{
    // Start from the stored settings, to keep those of options this version does not know
    nlohmann::json settings = m_api->GetSettings(SETTINGS_KEY);

    if(!settings.is_object())
    {
        settings = nlohmann::json::object();
    }

    for(const std::unique_ptr<SyncOption>& option : m_options)
    {
        settings[option->id().toStdString()] = option->settings();
    }

    m_api->SetSettings(SETTINGS_KEY, settings);
    m_api->SaveSettings();
}
