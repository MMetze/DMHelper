#include "ribbontabmap.h"
#include "ui_ribbontabmap.h"

RibbonTabMap::RibbonTabMap(QWidget* parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabMap)
{
    ui->setupUi(this);
}

RibbonTabMap::~RibbonTabMap()
{
    delete ui;
}

QBoxLayout* RibbonTabMap::getGroupLayout() const
{
    return ui->layoutGroups;
}
