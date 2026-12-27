// SPDX-License-Identifier: GPL-2.0-or-later

#include "SyncPage.h"

#include <QScrollArea>
#include <QVBoxLayout>

QWidget* createSyncPage(const std::vector<std::unique_ptr<SyncOption>>& options)
{
    QScrollArea*    page    = new QScrollArea();
    QWidget*        content = new QWidget();
    QVBoxLayout*    layout  = new QVBoxLayout(content);

    for(const std::unique_ptr<SyncOption>& option : options)
    {
        layout->addWidget(option->createWidget());
    }

    layout->addStretch();

    page->setFrameShape(QFrame::NoFrame);
    page->setWidgetResizable(true);
    page->setWidget(content);

    return page;
}
