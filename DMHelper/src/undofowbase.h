#ifndef UNDOFOWBASE_H
#define UNDOFOWBASE_H

#include <QUndoCommand>
#include <QHash>
#include <QImage>
#include <QByteArray>

class QPaintDevice;
class QDomDocument;
class QDomElement;
class QDir;
class LayerFow;

class UndoFowBase : public QUndoCommand
{
public:
    UndoFowBase(LayerFow* layer, const QString & text);
    virtual ~UndoFowBase() override;

    virtual void undo() override;
    virtual void redo() override;
    virtual void apply() = 0;

    virtual QDomElement outputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) const = 0;
    virtual void inputXML(const QDomElement &element, bool isImport) = 0;

    virtual bool isRemoved() const;
    virtual void setRemoved(bool removed);

    virtual int getType() const;
    virtual UndoFowBase* clone() const = 0;

    void setLayer(LayerFow* layer);
    LayerFow* getLayer() const;

    // Unique for the program run (a copy gets its own): tells actions apart even if one is created at the address of a
    // deleted one
    quint64 getSerial() const;

    // Undo without replaying the whole fog: the pixels this action painted over, by tile (filled in by LayerFow while
    // the action paints for the DM, never during replay). Invalid when some were dropped (memory budget, new image).
    // Tiles are kept small: a tile of one colour is kept as that colour, others as compressed alpha values.
    void startBackup();
    void clearBackup();
    bool hasBackup() const;
    bool isBackupValid() const;
    qint64 getBackupBytes() const;
    bool hasBackupTile(quint64 key) const;
    void addBackupTile(quint64 key, const QImage& tile);
    QList<quint64> getBackupTileKeys() const;
    QImage getBackupTile(quint64 key) const;

protected:
    struct BackupTile
    {
        enum Kind
        {
            Kind_Uniform,       // every pixel is uniformPixel
            Kind_AlphaPlane,    // data: compressed alpha -> pixel table, then one alpha byte per pixel
            Kind_Raw            // data: compressed pixels
        };

        Kind kind;
        QSize size;
        quint32 uniformPixel;
        QByteArray data;
    };

    static BackupTile encodeTile(const QImage& tile);
    static QImage decodeTile(const BackupTile& tile);

    LayerFow* _layer;
    bool _removed;
    QHash<quint64, BackupTile> _backupTiles;
    qint64 _backupBytes;
    bool _backupValid;
    quint64 _serial;
};

#endif // UNDOFOWBASE_H
