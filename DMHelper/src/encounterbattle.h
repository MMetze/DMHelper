#ifndef ENCOUNTERBATTLE_H
#define ENCOUNTERBATTLE_H

#include "encountertext.h"
#include <QDomElement>

class QDomDocument;
class BattleDialogModel;
class AudioTrack;
class Layer;

class EncounterBattle : public EncounterText
{
    Q_OBJECT
    // Builds a battle in place of a legacy map: needs to give it the map's id and set it up without signals
    friend class LegacyMapConverter;

public:

    explicit EncounterBattle(const QString& encounterName = QString(), QObject *parent = nullptr);
    virtual ~EncounterBattle() override;

    // From CampaignObjectBase
    virtual void inputXML(const QDomElement &element, bool isImport) override;
    virtual void copyValues(const CampaignObjectBase* other) override;

    virtual int getObjectType() const override;
    virtual QIcon getDefaultIcon() override;

    virtual bool hasData() const;

    // A battle without any token layer is shown and offered as a map
    bool isMap() const;

    // The map picture: the lowest image or video layer (also through a layer reference), its file and a preview
    Layer* getMapMediaLayer() const;
    QString getMapFileName() const;
    QImage getMapPreviewImage() const;

    AudioTrack* getAudioTrack();
    QUuid getAudioTrackId();
    void setAudioTrack(AudioTrack* track);

    void createBattleDialogModel();
    void setBattleDialogModel(BattleDialogModel* model);
    BattleDialogModel* getBattleDialogModel() const;
    void removeBattleDialogModel();

    void inputXMLBattle(const QDomElement &element, bool isImport);

protected:
    virtual QDomElement createOutputXML(QDomDocument &doc) override;
    virtual void internalOutputXML(QDomDocument &doc, QDomElement &element, QDir& targetDirectory, bool isExport) override;
    virtual bool belongsToObject(QDomElement& element) override;
    virtual void internalPostProcessXML(const QDomElement &element, bool isImport) override;

    BattleDialogModel* createNewBattle(QPointF combatantPos);

    void connectFrameToModel();
    void disconnectFrameFromModel();
    void connectModelLayers();
    void connectTokenLayers();

protected slots:
    void handleLayersChanged();

protected:
    QUuid _audioTrackId;
    BattleDialogModel* _battleModel;
    bool _showsMapIcon;

};

#endif // ENCOUNTERBATTLE_H
