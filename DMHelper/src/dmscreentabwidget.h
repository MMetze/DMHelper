#ifndef DMSCREENTABWIDGET_H
#define DMSCREENTABWIDGET_H

#include <QTabWidget>
#include <QList>
#include <QDomElement>

namespace Ui {
class DMScreenTabWidget;
}

class QLabel;
class QGridLayout;

// The DM Screen: reference tables for the campaign's ruleset. The tabs, sections, columns and rows all come from the
// ruleset's DM Screen data file (Ruleset::getDMScreenFile, format in dev/architecture/dm-screen.md); the .ui file is
// only the empty tab widget.
class DMScreenTabWidget : public QTabWidget
{
    Q_OBJECT

public:
    explicit DMScreenTabWidget(const QString& dmScreenFile, QWidget *parent = nullptr);
    ~DMScreenTabWidget();

    // True if the data file was read and gave at least one tab
    bool isLoaded() const;

private:
    // One column of a section's table
    struct Column
    {
        QString _key;
        QString _title;
        Qt::Alignment _alignment;
        bool _wrap;
        int _width;
    };

    // One line of a section's table, in display order
    enum EntryType
    {
        EntryType_Group,
        EntryType_Item,
        EntryType_ItemWithSubitems,
        EntryType_Subitem
    };

    bool readDMScreen(const QString& dmScreenFile);
    void readTab(const QDomElement& tabElement, const QString& attribution);
    QWidget* createSection(const QDomElement& sectionElement);
    QList<Column> readColumns(const QDomElement& sectionElement) const;
    void addEntries(const QDomElement& parentElement, QList<QDomElement>& elements, QList<EntryType>& types) const;
    void fillGrid(QGridLayout& grid, const QList<Column>& columns, const QList<QDomElement>& elements, const QList<EntryType>& types, int first, int count);
    QLabel* createLabel(const QString& text, Qt::Alignment alignment, bool wrap = false, int width = 0);

    Ui::DMScreenTabWidget *ui;
};

#endif // DMSCREENTABWIDGET_H
