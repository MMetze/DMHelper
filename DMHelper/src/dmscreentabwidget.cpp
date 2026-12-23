#include "dmscreentabwidget.h"
#include "ui_dmscreentabwidget.h"
#include <QScrollArea>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>
#include <QDomDocument>
#include <QDebug>

// Data file format (see dev/architecture/dm-screen.md)
static const char* const DMSCREEN_ROOT_TAG = "dmscreen";
static const char* const DMSCREEN_TAB_TAG = "tab";
static const char* const DMSCREEN_ROW_TAG = "row";
static const char* const DMSCREEN_SECTION_TAG = "section";
static const char* const DMSCREEN_COLUMN_TAG = "column";
static const char* const DMSCREEN_GROUP_TAG = "group";
static const char* const DMSCREEN_ITEM_TAG = "item";
static const char* const DMSCREEN_SUBITEM_TAG = "subitem";
static const char* const DMSCREEN_NOTE_TAG = "note";
static const char* const DMSCREEN_ATTRIBUTION_TAG = "attribution";
static const char* const DMSCREEN_ALIGN_LEFT = "left";
static const char* const DMSCREEN_ALIGN_CENTER = "center";
static const char* const DMSCREEN_ALIGN_RIGHT = "right";
static constexpr int DMSCREEN_DEFAULT_SPLIT = 1;

// Layout of the generated tables
static constexpr int DMSCREEN_SECTION_TITLE_POINT_SIZE = 14;
static constexpr int DMSCREEN_ROW_SPACING = 24;
static constexpr int DMSCREEN_SECTION_SPACING = 30;
static constexpr int DMSCREEN_BLOCK_SPACING = 20;
static constexpr int DMSCREEN_GRID_HORIZONTAL_SPACING = 12;
static constexpr int DMSCREEN_GRID_VERTICAL_SPACING = 2;
static constexpr int DMSCREEN_SUBITEM_INDENT = 20;
static constexpr int DMSCREEN_WRAP_COLUMN_DEFAULT_WIDTH = 360;

DMScreenTabWidget::DMScreenTabWidget(const QString& dmScreenFile, QWidget *parent) :
    QTabWidget(parent),
    ui(new Ui::DMScreenTabWidget)
{
    ui->setupUi(this);
    setAttribute(Qt::WA_StyledBackground, true);

    readDMScreen(dmScreenFile);
}

DMScreenTabWidget::~DMScreenTabWidget()
{
    delete ui;
}

bool DMScreenTabWidget::isLoaded() const
{
    return count() > 0;
}

bool DMScreenTabWidget::readDMScreen(const QString& dmScreenFile)
{
    qDebug() << "[DMScreen] Reading DM Screen file: " << dmScreenFile;

    QFile file(dmScreenFile);
    if(!file.open(QIODevice::ReadOnly))
    {
        qDebug() << "[DMScreen] ERROR: Unable to read the DM Screen file: " << QFileInfo(file).filePath();
        return false;
    }

    QTextStream in(&file);
    in.setEncoding(QStringConverter::Utf8);
    QDomDocument doc;
    QDomDocument::ParseResult contentResult = doc.setContent(in.readAll());
    file.close();

    if(!contentResult)
    {
        qDebug() << "[DMScreen] ERROR: Unable to parse the DM Screen file at line " << contentResult.errorLine << ", column " << contentResult.errorColumn << ": " << contentResult.errorMessage;
        return false;
    }

    QDomElement root = doc.documentElement();
    if((root.isNull()) || (root.tagName() != QString::fromLatin1(DMSCREEN_ROOT_TAG)))
    {
        qDebug() << "[DMScreen] ERROR: The DM Screen file has no <" << DMSCREEN_ROOT_TAG << "> root element.";
        return false;
    }

    const QString attribution = root.firstChildElement(QString::fromLatin1(DMSCREEN_ATTRIBUTION_TAG)).text().simplified();

    QDomElement tabElement = root.firstChildElement(QString::fromLatin1(DMSCREEN_TAB_TAG));
    while(!tabElement.isNull())
    {
        readTab(tabElement, attribution);
        tabElement = tabElement.nextSiblingElement(QString::fromLatin1(DMSCREEN_TAB_TAG));
    }

    qDebug() << "[DMScreen] Completed reading the DM Screen: " << count() << " tabs";
    return isLoaded();
}

void DMScreenTabWidget::readTab(const QDomElement& tabElement, const QString& attribution)
{
    QScrollArea* scrollArea = new QScrollArea();
    scrollArea->setWidgetResizable(true);

    QWidget* contents = new QWidget();
    QVBoxLayout* contentsLayout = new QVBoxLayout(contents);
    contentsLayout->setSpacing(DMSCREEN_ROW_SPACING);

    // A tab holds rows of sections side by side; a section directly in the tab is a row of its own
    QDomElement child = tabElement.firstChildElement();
    while(!child.isNull())
    {
        QHBoxLayout* rowLayout = nullptr;
        if(child.tagName() == QString::fromLatin1(DMSCREEN_ROW_TAG))
        {
            rowLayout = new QHBoxLayout();
            QDomElement sectionElement = child.firstChildElement(QString::fromLatin1(DMSCREEN_SECTION_TAG));
            while(!sectionElement.isNull())
            {
                rowLayout->addWidget(createSection(sectionElement), 0, Qt::AlignTop);
                sectionElement = sectionElement.nextSiblingElement(QString::fromLatin1(DMSCREEN_SECTION_TAG));
            }
        }
        else if(child.tagName() == QString::fromLatin1(DMSCREEN_SECTION_TAG))
        {
            rowLayout = new QHBoxLayout();
            rowLayout->addWidget(createSection(child), 0, Qt::AlignTop);
        }

        if(rowLayout)
        {
            rowLayout->setSpacing(DMSCREEN_SECTION_SPACING);
            rowLayout->addStretch();
            contentsLayout->addLayout(rowLayout);
        }

        child = child.nextSiblingElement();
    }

    contentsLayout->addStretch();

    if(!attribution.isEmpty())
    {
        QLabel* attributionLabel = createLabel(attribution, Qt::AlignLeft, true);
        QFont attributionFont = attributionLabel->font();
        attributionFont.setItalic(true);
        attributionLabel->setFont(attributionFont);
        attributionLabel->setTextInteractionFlags(Qt::TextBrowserInteraction);
        attributionLabel->setOpenExternalLinks(true);
        contentsLayout->addWidget(attributionLabel);
    }

    scrollArea->setWidget(contents);
    addTab(scrollArea, tabElement.attribute(QString("title")));
}

QWidget* DMScreenTabWidget::createSection(const QDomElement& sectionElement)
{
    QWidget* section = new QWidget();
    QVBoxLayout* sectionLayout = new QVBoxLayout(section);
    sectionLayout->setContentsMargins(0, 0, 0, 0);

    const QString title = sectionElement.attribute(QString("title"));
    if(!title.isEmpty())
    {
        QLabel* titleLabel = createLabel(title, Qt::AlignLeft);
        QFont titleFont = titleLabel->font();
        titleFont.setPointSize(DMSCREEN_SECTION_TITLE_POINT_SIZE);
        titleFont.setBold(true);
        titleLabel->setFont(titleFont);
        sectionLayout->addWidget(titleLabel);
    }

    const QList<Column> columns = readColumns(sectionElement);
    if(!columns.isEmpty())
    {
        QList<QDomElement> elements;
        QList<EntryType> types;
        addEntries(sectionElement, elements, types);

        // A long table can be split into several blocks side by side, each with its own column headers
        const int split = qMax(DMSCREEN_DEFAULT_SPLIT, sectionElement.attribute(QString("split"), QString::number(DMSCREEN_DEFAULT_SPLIT)).toInt());
        const int blockCount = elements.isEmpty() ? DMSCREEN_DEFAULT_SPLIT : qMin(split, static_cast<int>(elements.count()));
        const int blockSize = (static_cast<int>(elements.count()) + blockCount - 1) / blockCount;

        QHBoxLayout* blocksLayout = new QHBoxLayout();
        blocksLayout->setSpacing(DMSCREEN_BLOCK_SPACING);
        for(int block = 0; block < blockCount; ++block)
        {
            const int first = block * blockSize;
            if((block > 0) && (first >= elements.count()))
                break;

            QGridLayout* grid = new QGridLayout();
            grid->setHorizontalSpacing(DMSCREEN_GRID_HORIZONTAL_SPACING);
            grid->setVerticalSpacing(DMSCREEN_GRID_VERTICAL_SPACING);
            fillGrid(*grid, columns, elements, types, first, blockSize);
            blocksLayout->addLayout(grid);
            blocksLayout->setAlignment(grid, Qt::AlignTop);
        }
        blocksLayout->addStretch();
        sectionLayout->addLayout(blocksLayout);
    }

    QDomElement noteElement = sectionElement.firstChildElement(QString::fromLatin1(DMSCREEN_NOTE_TAG));
    while(!noteElement.isNull())
    {
        sectionLayout->addWidget(createLabel(noteElement.text().simplified(), Qt::AlignLeft, true));
        noteElement = noteElement.nextSiblingElement(QString::fromLatin1(DMSCREEN_NOTE_TAG));
    }

    return section;
}

QList<DMScreenTabWidget::Column> DMScreenTabWidget::readColumns(const QDomElement& sectionElement) const
{
    QList<Column> result;

    QDomElement columnElement = sectionElement.firstChildElement(QString::fromLatin1(DMSCREEN_COLUMN_TAG));
    while(!columnElement.isNull())
    {
        Column column;
        column._key = columnElement.attribute(QString("key"));
        column._title = columnElement.attribute(QString("title"));
        column._wrap = static_cast<bool>(columnElement.attribute(QString("wrap")).toInt());
        column._width = columnElement.attribute(QString("width")).toInt();
        if((column._wrap) && (column._width <= 0))
            column._width = DMSCREEN_WRAP_COLUMN_DEFAULT_WIDTH;

        // The first column (the item's name) and wrapped text read best left-aligned; values default to centred
        const QString align = columnElement.attribute(QString("align"));
        if(align == QString::fromLatin1(DMSCREEN_ALIGN_LEFT))
            column._alignment = Qt::AlignLeft;
        else if(align == QString::fromLatin1(DMSCREEN_ALIGN_RIGHT))
            column._alignment = Qt::AlignRight;
        else if(align == QString::fromLatin1(DMSCREEN_ALIGN_CENTER))
            column._alignment = Qt::AlignHCenter;
        else
            column._alignment = ((result.isEmpty()) || (column._wrap)) ? Qt::AlignLeft : Qt::AlignHCenter;

        result.append(column);
        columnElement = columnElement.nextSiblingElement(QString::fromLatin1(DMSCREEN_COLUMN_TAG));
    }

    return result;
}

void DMScreenTabWidget::addEntries(const QDomElement& parentElement, QList<QDomElement>& elements, QList<EntryType>& types) const
{
    QDomElement child = parentElement.firstChildElement();
    while(!child.isNull())
    {
        if(child.tagName() == QString::fromLatin1(DMSCREEN_GROUP_TAG))
        {
            elements.append(child);
            types.append(EntryType_Group);
            addEntries(child, elements, types);
        }
        else if(child.tagName() == QString::fromLatin1(DMSCREEN_ITEM_TAG))
        {
            QDomElement subitem = child.firstChildElement(QString::fromLatin1(DMSCREEN_SUBITEM_TAG));
            elements.append(child);
            types.append(subitem.isNull() ? EntryType_Item : EntryType_ItemWithSubitems);
            while(!subitem.isNull())
            {
                elements.append(subitem);
                types.append(EntryType_Subitem);
                subitem = subitem.nextSiblingElement(QString::fromLatin1(DMSCREEN_SUBITEM_TAG));
            }
        }

        child = child.nextSiblingElement();
    }
}

void DMScreenTabWidget::fillGrid(QGridLayout& grid, const QList<Column>& columns, const QList<QDomElement>& elements, const QList<EntryType>& types, int first, int count)
{
    for(int c = 0; c < columns.count(); ++c)
    {
        QLabel* header = createLabel(columns.at(c)._title, columns.at(c)._alignment);
        QFont headerFont = header->font();
        headerFont.setBold(true);
        headerFont.setUnderline(true);
        header->setFont(headerFont);
        grid.addWidget(header, 0, c);
    }

    int gridRow = 1;
    const int last = qMin(elements.count(), first + count);
    for(int i = first; i < last; ++i)
    {
        const QDomElement& element = elements.at(i);
        const EntryType type = types.at(i);

        if(type == EntryType_Group)
        {
            QLabel* groupLabel = createLabel(element.attribute(QString("title")), Qt::AlignLeft);
            QFont groupFont = groupLabel->font();
            groupFont.setBold(true);
            groupFont.setItalic(true);
            groupLabel->setFont(groupFont);
            grid.addWidget(groupLabel, gridRow, 0, 1, columns.count());
        }
        else
        {
            for(int c = 0; c < columns.count(); ++c)
            {
                const Column& column = columns.at(c);
                QLabel* cell = createLabel(element.attribute(column._key), column._alignment, column._wrap, column._width);
                if(c == 0)
                {
                    if(type == EntryType_Subitem)
                        cell->setIndent(DMSCREEN_SUBITEM_INDENT);

                    if(type == EntryType_ItemWithSubitems)
                    {
                        QFont parentFont = cell->font();
                        parentFont.setItalic(true);
                        cell->setFont(parentFont);
                    }
                }
                grid.addWidget(cell, gridRow, c, Qt::AlignTop);
            }
        }

        ++gridRow;
    }

    grid.setRowStretch(gridRow, 1);
}

QLabel* DMScreenTabWidget::createLabel(const QString& text, Qt::Alignment alignment, bool wrap, int width)
{
    QLabel* result = new QLabel(text);
    result->setAlignment(alignment | Qt::AlignTop);
    result->setWordWrap(wrap);
    if(width > 0)
        result->setFixedWidth(width);

    return result;
}
