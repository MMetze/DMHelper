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

public slots:
    void enableTab(RibbonFrame* page);
    void disableTab(RibbonFrame* page);

    void clickPublish();

    // Shows or hides the publish controls on every tab (hidden in PREP mode, where there is no publishing)
    void setPublishVisible(bool visible);

private slots:
    void handleIndexChanged(int index);

private:
    void applyPublishVisible(RibbonFrame* page);

    PublishButtonProxy _publishProxy;
    bool _publishVisible;
};

#endif // RIBBONMAIN_H
