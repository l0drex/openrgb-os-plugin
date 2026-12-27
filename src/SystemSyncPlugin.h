// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <memory>
#include <vector>

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QWidget>

#include "OpenRGBPluginInterface.h"
#include "core/ProfileChooser.h"
#include "core/RGBActions.h"
#include "core/SyncOption.h"

class SystemSyncPlugin : public QObject, public OpenRGBPluginInterface, private RGBActions
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID OpenRGBPluginInterface_IID FILE "metadata.json")
    Q_INTERFACES(OpenRGBPluginInterface)

public:
    SystemSyncPlugin();
    ~SystemSyncPlugin() override;

    OpenRGBPluginInfo   GetPluginInfo() override;
    unsigned int        GetPluginAPIVersion() override;

    void                Load(OpenRGBPluginAPIInterface* plugin_api_ptr) override;
    QWidget*            GetWidget() override;
    QMenu*              GetTrayMenu() override;
    void                Unload() override;
    void                OnProfileAboutToLoad() override;
    void                OnProfileLoad(nlohmann::json profile_data) override;
    nlohmann::json      OnProfileSave() override;
    unsigned char*      OnSDKCommand(unsigned int pkt_id, unsigned char* pkt_data, unsigned int* pkt_size) override;

    void                ProfileManagerUpdated(unsigned int update_reason) override;
    void                ResourceManagerUpdated(unsigned int update_reason) override;
    void                SettingsManagerUpdated(unsigned int update_reason) override;

private:
    QStringList         profiles() const override;
    bool                loadProfile(const QString& name) override;
    std::vector<Device> devices() const override;
    void                setColor(const QColor& color, const QStringList& devices) override;

    void                saveSettings();
    void                handleDevicesChanged();

    OpenRGBPluginAPIInterface*                  m_api = nullptr;
    std::vector<std::unique_ptr<SyncOption>>    m_options;
    std::unique_ptr<ProfileChooser>             m_chooser;
    QPointer<QWidget>                           m_page;
    QStringList                                 m_knownProfiles;

    /// Merges the bursts of updates that OpenRGB sends when devices change.
    QTimer                                      m_devicesTimer;
    bool                                        m_rescanned = false;
};
