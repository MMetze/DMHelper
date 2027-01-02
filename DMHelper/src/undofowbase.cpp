#include "undofowbase.h"
#include "layerfow.h"
#include "dmconstants.h"
#include <QtEndian>
#include <algorithm>
#include <cstring>

// Fog backups: zlib level 1 is several times faster than the default and still shrinks fog edges to a few KB per tile
static constexpr int FOW_BACKUP_COMPRESSION_LEVEL = 1;
// Alpha values 0..255: the size of the alpha -> pixel table of an alpha-plane tile
static constexpr int FOW_BACKUP_ALPHA_LEVELS = 256;
// Bytes of one ARGB32 pixel
static constexpr int FOW_BACKUP_PIXEL_BYTES = 4;

namespace
{
    quint64 nextSerial()
    {
        static quint64 serial = 0;
        return ++serial;
    }
}

UndoFowBase::UndoFowBase(LayerFow* layer, const QString & text) :
    QUndoCommand(text),
    _layer(layer),
    _removed(false),
    _backupTiles(),
    _backupBytes(0),
    _backupValid(false),
    _serial(nextSerial())
{
}

UndoFowBase::~UndoFowBase()
{
}

void UndoFowBase::undo()
{
    if(_layer)
       _layer->undoPaint();
}

void UndoFowBase::redo()
{
    // Painting for the DM (a new action or a redo): the layer keeps what it paints over, so undo needs no replay
    if(_layer)
        _layer->beginLiveAction(this, true);

    apply();

    if(_layer)
        _layer->endLiveAction();
}

bool UndoFowBase::isRemoved() const
{
    return _removed;
}

void UndoFowBase::setRemoved(bool removed)
{
    _removed = removed;
}

int UndoFowBase::getType() const
{
    return DMHelper::ActionType_Base;
}

void UndoFowBase::setLayer(LayerFow* layer)
{
    _layer = layer;
}

LayerFow* UndoFowBase::getLayer() const
{
    return _layer;
}

quint64 UndoFowBase::getSerial() const
{
    return _serial;
}

void UndoFowBase::startBackup()
{
    _backupTiles.clear();
    _backupBytes = 0;
    _backupValid = true;
}

void UndoFowBase::clearBackup()
{
    _backupTiles.clear();
    _backupBytes = 0;
    _backupValid = false;
}

bool UndoFowBase::hasBackup() const
{
    return (_backupValid) && (!_backupTiles.isEmpty());
}

bool UndoFowBase::isBackupValid() const
{
    return _backupValid;
}

qint64 UndoFowBase::getBackupBytes() const
{
    return _backupBytes;
}

bool UndoFowBase::hasBackupTile(quint64 key) const
{
    return _backupTiles.contains(key);
}

void UndoFowBase::addBackupTile(quint64 key, const QImage& tile)
{
    if((tile.isNull()) || (_backupTiles.contains(key)))
        return;

    BackupTile backupTile = encodeTile(tile);
    _backupBytes += static_cast<qint64>(sizeof(BackupTile)) + backupTile.data.size();
    _backupTiles.insert(key, backupTile);
}

QList<quint64> UndoFowBase::getBackupTileKeys() const
{
    return _backupTiles.keys();
}

QImage UndoFowBase::getBackupTile(quint64 key) const
{
    auto it = _backupTiles.constFind(key);
    if(it == _backupTiles.constEnd())
        return QImage();

    return decodeTile(it.value());
}

UndoFowBase::BackupTile UndoFowBase::encodeTile(const QImage& tile)
{
    const QImage source = (tile.format() == QImage::Format_ARGB32_Premultiplied) ? tile : tile.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    const int width = source.width();
    const int height = source.height();

    BackupTile result;
    result.size = source.size();
    result.uniformPixel = reinterpret_cast<const quint32*>(source.constScanLine(0))[0];

    // One pass: is it one colour, and is every pixel decided by its alpha alone (the fog colour at that alpha)?
    quint32 table[FOW_BACKUP_ALPHA_LEVELS];
    bool seen[FOW_BACKUP_ALPHA_LEVELS] = {};
    bool uniform = true;
    bool alphaDecides = true;
    QByteArray alphaPlane(width * height, Qt::Uninitialized);
    for(int y = 0; y < height; ++y)
    {
        const quint32* line = reinterpret_cast<const quint32*>(source.constScanLine(y));
        uchar* alphaLine = reinterpret_cast<uchar*>(alphaPlane.data()) + (y * width);
        for(int x = 0; x < width; ++x)
        {
            const quint32 pixel = line[x];
            const int alpha = qAlpha(pixel);
            alphaLine[x] = static_cast<uchar>(alpha);
            if(pixel != result.uniformPixel)
                uniform = false;

            if(!seen[alpha])
            {
                seen[alpha] = true;
                table[alpha] = pixel;
            }
            else if(table[alpha] != pixel)
            {
                alphaDecides = false;
            }
        }
    }

    if(uniform)
    {
        result.kind = BackupTile::Kind_Uniform;
        return result;
    }

    if(alphaDecides)
    {
        QByteArray raw;
        raw.reserve(static_cast<int>(sizeof(table)) + alphaPlane.size());
        for(int i = 0; i < FOW_BACKUP_ALPHA_LEVELS; ++i)
        {
            const quint32 entry = qToLittleEndian(seen[i] ? table[i] : 0u);
            raw.append(reinterpret_cast<const char*>(&entry), sizeof(entry));
        }
        raw.append(alphaPlane);
        result.kind = BackupTile::Kind_AlphaPlane;
        result.data = qCompress(raw, FOW_BACKUP_COMPRESSION_LEVEL);
        return result;
    }

    // Never expected for fog, but exact anyway
    QByteArray raw(width * height * FOW_BACKUP_PIXEL_BYTES, Qt::Uninitialized);
    for(int y = 0; y < height; ++y)
        std::memcpy(raw.data() + (y * width * FOW_BACKUP_PIXEL_BYTES), source.constScanLine(y), width * FOW_BACKUP_PIXEL_BYTES);
    result.kind = BackupTile::Kind_Raw;
    result.data = qCompress(raw, FOW_BACKUP_COMPRESSION_LEVEL);
    return result;
}

QImage UndoFowBase::decodeTile(const BackupTile& tile)
{
    QImage result(tile.size, QImage::Format_ARGB32_Premultiplied);
    if(result.isNull())
        return result;

    const int width = tile.size.width();
    const int height = tile.size.height();

    if(tile.kind == BackupTile::Kind_Uniform)
    {
        for(int y = 0; y < height; ++y)
        {
            quint32* line = reinterpret_cast<quint32*>(result.scanLine(y));
            std::fill(line, line + width, tile.uniformPixel);
        }
        return result;
    }

    const QByteArray raw = qUncompress(tile.data);
    if(tile.kind == BackupTile::Kind_AlphaPlane)
    {
        const qsizetype tableBytes = FOW_BACKUP_ALPHA_LEVELS * static_cast<qsizetype>(sizeof(quint32));
        if(raw.size() != tableBytes + (static_cast<qsizetype>(width) * height))
            return QImage();

        quint32 table[FOW_BACKUP_ALPHA_LEVELS];
        for(int i = 0; i < FOW_BACKUP_ALPHA_LEVELS; ++i)
        {
            quint32 entry;
            std::memcpy(&entry, raw.constData() + (i * sizeof(quint32)), sizeof(entry));
            table[i] = qFromLittleEndian(entry);
        }

        const uchar* alphaPlane = reinterpret_cast<const uchar*>(raw.constData()) + tableBytes;
        for(int y = 0; y < height; ++y)
        {
            quint32* line = reinterpret_cast<quint32*>(result.scanLine(y));
            const uchar* alphaLine = alphaPlane + (y * width);
            for(int x = 0; x < width; ++x)
                line[x] = table[alphaLine[x]];
        }
        return result;
    }

    if(raw.size() != static_cast<qsizetype>(width) * height * FOW_BACKUP_PIXEL_BYTES)
        return QImage();

    for(int y = 0; y < height; ++y)
        std::memcpy(result.scanLine(y), raw.constData() + (y * width * FOW_BACKUP_PIXEL_BYTES), width * FOW_BACKUP_PIXEL_BYTES);
    return result;
}
