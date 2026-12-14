#include "ribbonmain.h"
#include "ribbonframe.h"
#include "publishbuttonribbon.h"
#include <QDebug>

RibbonMain::RibbonMain(QWidget *parent) :
    QTabWidget(parent),
    _publishProxy(),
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

void RibbonMain::enableTab(RibbonFrame* page)
{
    if(!page)
        return;

    if(indexOf(page) == -1)
    {
        // New tabs go before the trailing tab, if it is shown
        int trailingIndex = ((_trailingTab) && (page != _trailingTab)) ? indexOf(_trailingTab) : -1;
        int index = (trailingIndex == -1) ? addTab(page, page->windowTitle()) : insertTab(trailingIndex, page, page->windowTitle());
        if(index > 1)
        {
            // Set the publish button of the new page to match the state of the Campaign Tab publish button
            RibbonFrame* campaignFrame = dynamic_cast<RibbonFrame*>(widget(1));
            if(campaignFrame)
            {
                page->getPublishRibbon()->setColor(campaignFrame->getPublishRibbon()->getColor());
                page->getPublishRibbon()->setRotation(campaignFrame->getPublishRibbon()->getRotation());
            }
        }
        _publishProxy.addPublishButton(page->getPublishRibbon());
        applyPublishVisible(page);
    }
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
        _publishProxy.removePublishButton(page->getPublishRibbon());
    }
}

void RibbonMain::setTrailingTab(RibbonFrame* page)
{
    _trailingTab = page;
    enableTab(page);
}

void RibbonMain::clickPublish()
{
    if(!_publishVisible)
        return;

    // Set the publishbutton of the new page to match the state of the Campaign Tab publish button
    RibbonFrame* campaignFrame = dynamic_cast<RibbonFrame*>(widget(1));
    if(!campaignFrame)
        return;

    PublishButtonRibbon* publishRibbon = campaignFrame->getPublishRibbon();
    if(!publishRibbon)
        return;

    publishRibbon->clickPublish();
}

void RibbonMain::setPublishVisible(bool visible)
{
    _publishVisible = visible;
    for(int i = 0; i < count(); ++i)
        applyPublishVisible(dynamic_cast<RibbonFrame*>(widget(i)));
}

void RibbonMain::handleIndexChanged(int index)
{
    qDebug() << "[RibbonMain] Ribbon index changed to " << index;
}

void RibbonMain::applyPublishVisible(RibbonFrame* page)
{
    if((page) && (page->getPublishRibbon()))
        page->getPublishRibbon()->setVisible(_publishVisible);
}
