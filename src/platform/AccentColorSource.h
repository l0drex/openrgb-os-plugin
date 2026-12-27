// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <QColor>
#include <QObject>

/// Watches the accent color of the system.
class AccentColorSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Begin watching. changed() is emitted once the current value is known.
    virtual void    start() = 0;

    /// Invalid if there is no accent color, or if it is not known (yet).
    QColor          current() const { return m_current; }

signals:
    /// current() has a new value. Never emitted for repeated values.
    void changed();

protected:
    void setCurrent(const QColor& color)
    {
        if(color != m_current)
        {
            m_current = color;
            emit changed();
        }
    }

private:
    QColor m_current;
};
