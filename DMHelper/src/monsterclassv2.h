#ifndef MONSTERCLASSV2_H
#define MONSTERCLASSV2_H

#include "templateobject.h"
#include "perroundresource.h"
#include <QObject>

class QDomElement;

class MonsterClassv2 : public QObject, public TemplateObject
{
    Q_OBJECT
public:
    explicit MonsterClassv2(const QString& name, QObject *parent = nullptr);
    explicit MonsterClassv2(const QDomElement &element, bool isImport, QObject *parent = nullptr);

    void inputXML(const QDomElement &element, bool isImport);
    QDomElement outputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) const;

    void beginBatchChanges();
    void endBatchChanges();

    int getType() const;
    bool getPrivate() const;

    int getIconCount() const;
    QStringList getIconList() const;
    QString getIcon(int index = 0) const;
    QPixmap getIconPixmap(DMHelper::PixmapSize iconSize, int index = 0);
    QColor getBackgroundColor();

    void cloneMonster(MonsterClassv2& other);

    // Per-round resources (legendary actions, recharge abilities, etc.) — definition only.
    // Per-instance current values live on BattleDialogModelMonsterBase.
    static const char* PER_ROUND_RESOURCES_KEY;
    QList<PerRoundResource> getPerRoundResources() const;
    PerRoundResource getPerRoundResource(const QString& name) const;
    void setPerRoundResources(const QList<PerRoundResource>& resources);
    void appendPerRoundResource(const PerRoundResource& resource);

    static int convertSizeToCategory(const QString& monsterSize);
    static QString convertCategoryToSize(int category);
    static qreal convertSizeCategoryToScaleFactor(int category);
    static qreal convertSizeToScaleFactor(const QString& monsterSize);
    static void outputValue(QDomDocument &doc, QDomElement &element, bool isExport, const QString& valueName, const QString& valueText);

public slots:
    void setPrivate(bool isPrivate);
    int addIcon(const QString& iconFile); // Returns the index of the icon, also if it was already there, or -1 if it can't be loaded
    void setIcon(int index, const QString& iconFile);
    void removeIcon(int index);
    void removeIcon(const QString& iconFile);
    void searchForIcons();
    void refreshIconPixmaps();
    void clearIcon();
    void setBackgroundColor(const QColor& color);

signals:
    void iconChanged(MonsterClassv2* monsterClass);
    void dirty();

protected:
    virtual QHash<QString, QVariant>* valueHash() override;
    virtual const QHash<QString, QVariant>* valueHash() const override;
    virtual void declareDirty() override;

    void registerChange();
    void readIcons(const QDomElement& element, bool isImport);
    void writeIcons(QDomDocument &doc, QDomElement& element, QDir& targetDirectory, bool isExport) const;

    bool _private;
    QStringList _icons;

    QHash<QString, QVariant> _allValues;

    bool _batchChanges;
    bool _changesMade;
    bool _iconChanged;

    QList<ScaledPixmap> _scaledPixmaps;
    QColor _backgroundColor;
};

#endif // MONSTERCLASSV2_H
