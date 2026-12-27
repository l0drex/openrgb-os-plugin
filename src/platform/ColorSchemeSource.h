// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QObject>

enum class ColorScheme
{
    Unknown,        ///< Not reported (yet), or not available on this system
    NoPreference,
    Dark,
    Light,
};

/// Watches the light/dark preference of the system.
class ColorSchemeSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Begin watching. changed() is emitted once the current value is known.
    virtual void    start() = 0;

    ColorScheme     current() const { return m_current; }

signals:
    /// current() has a new value. Never emitted for repeated values.
    void changed();

protected:
    void setCurrent(ColorScheme scheme)
    {
        if(scheme != m_current)
        {
            m_current = scheme;
            emit changed();
        }
    }

private:
    ColorScheme m_current = ColorScheme::Unknown;
};
