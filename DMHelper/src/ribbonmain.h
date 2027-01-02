#ifndef RIBBONMAIN_H
#define RIBBONMAIN_H

#include <QTabWidget>
#include "publishbuttonproxy.h"

class RibbonFrame;
class PublishButtonRibbon;

class RibbonMain : public QTabWidget
{
    Q_OBJECT

public:
    explicit RibbonMain(QWidget *parent = nullptr);
    ~RibbonMain();

    PublishButtonProxy* getPublishRibbon();

    // The one set of Player's Window controls (in the toolbox). The ribbon tabs have no publish controls of their own.
    void setPublishButtons(PublishButtonRibbon* publishButtons);
    PublishButtonRibbon* getPublishButtons() const;

public slots:
    // Adds the tab if it is not shown: at the given position, or (position < 0) at the end, before the trailing tab.
    // The tab is labelled with title, or with the page's window title if title is empty.
    void enableTab(RibbonFrame* page, int position = -1, const QString& title = QString());
    void disableTab(RibbonFrame* page);

    // Shows the given tab and keeps it after every tab enabled later
    void setTrailingTab(RibbonFrame* page);

    void clickPublish();

    // Publishing with Ctrl+P is only possible in PLAY mode
    void setPublishVisible(bool visible);

private slots:
    void handleIndexChanged(int index);

private:
    PublishButtonProxy _publishProxy;
    PublishButtonRibbon* _publishButtons;
    bool _publishVisible;
    RibbonFrame* _trailingTab;
};

#endif // RIBBONMAIN_H
