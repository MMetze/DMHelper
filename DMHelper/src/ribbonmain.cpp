#include "ribbonmain.h"
#include "ribbonframe.h"
#include "publishbuttonribbon.h"
#include <QDebug>

RibbonMain::RibbonMain(QWidget *parent) :
    QTabWidget(parent),
    _publishProxy(),
    _publishButtons(nullptr),
    _publishVisible(true),
    _trailingTab(nullptr)
{
    connect(this, &QTabWidget::currentChanged, this, &RibbonMain::handleIndexChanged);
}

RibbonMain::~RibbonMain()
{
}

PublishButtonProxy* RibbonMain::getPublishRibbon()
{
    return &_publishProxy;
}

void RibbonMain::setPublishButtons(PublishButtonRibbon* publishButtons)
{
    if(_publishButtons == publishButtons)
        return;

    if(_publishButtons)
        _publishProxy.removePublishButton(_publishButtons);

    _publishButtons = publishButtons;

    if(_publishButtons)
        _publishProxy.addPublishButton(_publishButtons);
}

PublishButtonRibbon* RibbonMain::getPublishButtons() const
{
    return _publishButtons;
}

void RibbonMain::enableTab(RibbonFrame* page, int position, const QString& title)
{
    if((!page) || (indexOf(page) != -1))
        return;

    const QString label = title.isEmpty() ? page->windowTitle() : title;
    if(position >= 0)
    {
        insertTab(qMin(position, count()), page, label);
        return;
    }

    // New tabs go before the trailing tab, if it is shown
    int trailingIndex = ((_trailingTab) && (page != _trailingTab)) ? indexOf(_trailingTab) : -1;
    if(trailingIndex == -1)
        addTab(page, label);
    else
        insertTab(trailingIndex, page, label);
}

void RibbonMain::disableTab(RibbonFrame* page)
{
    if(!page)
        return;

    int pageIndex = indexOf(page);
    if(pageIndex != -1)
    {
        removeTab(pageIndex);
        page->hide();
    }
}

void RibbonMain::setTrailingTab(RibbonFrame* page)
{
    _trailingTab = page;
    enableTab(page);
}

void RibbonMain::clickPublish()
{
    if((!_publishVisible) || (!_publishButtons))
        return;

    _publishButtons->clickPublish();
}

void RibbonMain::setPublishVisible(bool visible)
{
    _publishVisible = visible;
}

void RibbonMain::handleIndexChanged(int index)
{
    qDebug() << "[RibbonMain] Ribbon index changed to " << index;
}
