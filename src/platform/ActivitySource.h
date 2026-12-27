// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <vector>

#include <QObject>
#include <QString>

struct Activity
{
    QString id;     ///< Stays the same when the activity is renamed
    QString name;

    bool operator==(const Activity& other) const { return id == other.id && name == other.name; }
};

/// Watches the activities of the desktop, and which one is in use.
class ActivitySource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    /// Begin watching. The signals are emitted once the values are known.
    virtual void                    start() = 0;

    /// Empty if the desktop has no activities, or if they are not known (yet).
    const std::vector<Activity>&    activities() const { return m_activities; }
    /// The ID of the current activity, or empty.
    QString                         current() const { return m_current; }

signals:
    void activitiesChanged();
    void currentChanged();

protected:
    void setActivities(const std::vector<Activity>& activities)
    {
        if(!(activities == m_activities))
        {
            m_activities = activities;
            emit activitiesChanged();
        }
    }

    void setCurrent(const QString& id)
    {
        if(id != m_current)
        {
            m_current = id;
            emit currentChanged();
        }
    }

private:
    std::vector<Activity>   m_activities;
    QString                 m_current;
};
