// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <optional>

#include <QObject>

/// Watches whether a game has requested the game mode of the system.
class GameModeSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Begin watching. changed() is emitted once the current value is known.
    virtual void        start() = 0;

    /// Empty if it is not known (yet).
    std::optional<bool> active() const { return m_active; }

signals:
    /// active() has a new value. Never emitted for repeated values.
    void changed();

protected:
    void setActive(bool active)
    {
        if(m_active != active)
        {
            m_active = active;
            emit changed();
        }
    }

private:
    std::optional<bool> m_active;
};
