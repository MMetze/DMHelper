#include "audiotrackedit.h"
#include "ui_audiotrackedit.h"
#include "audiotrack.h"
#include "controlhub.h"
#include "ribbontabaudio.h"
#include "undosupport.h"
#include "undocampaignobject.h"
#include <QUndoStack>
#include <QTimer>
#include <QtMath>
#include <QDebug>

// Steps of the ribbon's volume slider (RibbonTabAudio: 0..100). Volumes on the same step are the same volume, so the
// slider showing a track's volume never changes it (or adds an undo step).
static constexpr float VOLUME_SLIDER_STEPS = 100.f;

namespace
{
    AudioTrack* trackOf(CampaignObjectBase* object)
    {
        return dynamic_cast<AudioTrack*>(object);
    }
}

AudioTrackEdit::AudioTrackEdit(QWidget *parent) :
    CampaignObjectFrame(parent),
    ui(new Ui::AudioTrackEdit),
    _track(nullptr),
    _undoIndexConnection()
{
    ui->setupUi(this);
}

AudioTrackEdit::~AudioTrackEdit()
{
    delete ui;
}

void AudioTrackEdit::activateObject(CampaignObjectBase* object, PublishGLRenderer* currentRenderer)
{
    Q_UNUSED(currentRenderer);

    AudioTrack* track = dynamic_cast<AudioTrack*>(object);
    if(!track)
        return;

    if(_track != nullptr)
    {
        qDebug() << "[AudioTrackEdit] ERROR: New audio track activated without deactivating the previous track object first!";
        deactivateObject();
    }

    setTrack(track);
}

void AudioTrackEdit::deactivateObject()
{
    if(!_track)
    {
        qDebug() << "[AudioTrackEdit] WARNING: Invalid (nullptr) track object deactivated!";
        return;
    }

    setTrack(nullptr);
}

void AudioTrackEdit::bindControls(ControlHub* hub)
{
    CampaignObjectFrame::bindControls(hub);

    RibbonTabAudio* audioControls = hub ? hub->getAudioControls() : nullptr;
    if(!audioControls)
        return;

    addControlConnection(connect(this, &AudioTrackEdit::trackTypeChanged, audioControls, &RibbonTabAudio::setTrackType));
    addControlConnection(connect(audioControls, &RibbonTabAudio::playClicked, this, &AudioTrackEdit::play));
    addControlConnection(connect(audioControls, &RibbonTabAudio::pauseClicked, this, &AudioTrackEdit::pause));
    addControlConnection(connect(audioControls, &RibbonTabAudio::stopClicked, this, &AudioTrackEdit::stop));
    addControlConnection(connect(this, &AudioTrackEdit::trackStatusChanged, audioControls, &RibbonTabAudio::setTrackStatus));
    addControlConnection(connect(audioControls, &RibbonTabAudio::repeatClicked, this, &AudioTrackEdit::setRepeat));
    addControlConnection(connect(this, &AudioTrackEdit::repeatChanged, audioControls, &RibbonTabAudio::setRepeat));
    addControlConnection(connect(audioControls, &RibbonTabAudio::muteClicked, this, &AudioTrackEdit::setMute));
    addControlConnection(connect(this, &AudioTrackEdit::muteChanged, audioControls, &RibbonTabAudio::setMute));
    addControlConnection(connect(audioControls, &RibbonTabAudio::volumeChanged, this, &AudioTrackEdit::setVolume));
    addControlConnection(connect(this, &AudioTrackEdit::volumeChanged, audioControls, &RibbonTabAudio::setVolume));
}

void AudioTrackEdit::setTrack(AudioTrack* track)
{
    if(_track)
    {
        disconnect(_track, &AudioTrack::trackStatusChanged, this, &AudioTrackEdit::trackStatusChanged);
    }

    _track = track;

    // The track's own undo history (repeat, mute, volume; see dev/architecture/undo.md)
    disconnect(_undoIndexConnection);
    QUndoStack* undoStack = UndoSupport::getEntryStack(_track);
    if(undoStack)
    {
        _undoIndexConnection = connect(undoStack, &QUndoStack::indexChanged, this, [this]() {
            if(!UndoSupport::isPushing())
                refreshControls();
        });
    }
    setUndoStack(undoStack);

    if(_track)
    {
        refreshControls();
        connect(_track, &AudioTrack::trackStatusChanged, this, &AudioTrackEdit::trackStatusChanged);
    }
}

void AudioTrackEdit::refreshControls()
{
    if(!_track)
        return;

    emit trackTypeChanged(_track->getAudioType());
    emit trackStatusChanged(_track->getTrackStatus());
    emit repeatChanged(_track->isRepeat());
    emit muteChanged(_track->isMuted());
    emit volumeChanged(_track->getVolume());
}

/*
void AudioTrackEdit::setPlay(bool checked)
{
    if((!_track) || (checked == _track->isPlaying()))
        return;

    if(checked)
    {
        _track->play();

        if(_track->getAudioType() == DMHelper::AudioType_Syrinscape)
            QTimer::singleShot(500, this, &AudioTrackEdit::unclick);
    }
    else
    {
        _track->stop();
    }

    emit playChanged(checked);
}
*/

void AudioTrackEdit::play()
{
    if((!_track) || (_track->getTrackStatus() == AudioTrack::AudioTrackStatus_Play))
        return;

    _track->play();
    emit trackStatusChanged(AudioTrack::AudioTrackStatus_Play);
}

void AudioTrackEdit::pause()
{
    if((!_track) || (_track->getTrackStatus() != AudioTrack::AudioTrackStatus_Play))
        return;

    _track->pause();
    emit trackStatusChanged(AudioTrack::AudioTrackStatus_Pause);
}

void AudioTrackEdit::stop()
{
    if((!_track) || (_track->getTrackStatus() == AudioTrack::AudioTrackStatus_Stop))
        return;

    _track->stop();
    emit trackStatusChanged(AudioTrack::AudioTrackStatus_Stop);
}

void AudioTrackEdit::setRepeat(bool checked)
{
    if((!_track) || (_track->isRepeat() == checked))
        return;

    pushTrackValue(checked ? tr("Repeat %1") : tr("Don't Repeat %1"),
                   [](CampaignObjectBase* object, const QVariant& value) { if(AudioTrack* track = trackOf(object)) track->setRepeat(value.toBool()); },
                   _track->isRepeat(), checked, false);
}

void AudioTrackEdit::setMute(bool checked)
{
    if((!_track) || (_track->isMuted() == checked))
        return;

    pushTrackValue(checked ? tr("Mute %1") : tr("Unmute %1"),
                   [](CampaignObjectBase* object, const QVariant& value) { if(AudioTrack* track = trackOf(object)) track->setMute(value.toBool()); },
                   _track->isMuted(), checked, false);
}

void AudioTrackEdit::setVolume(float volume)
{
    if((!_track) || (qRound(_track->getVolume() * VOLUME_SLIDER_STEPS) == qRound(volume * VOLUME_SLIDER_STEPS)))
        return;

    // Dragging the slider is one step
    pushTrackValue(tr("Change Volume of %1"),
                   [](CampaignObjectBase* object, const QVariant& value) { if(AudioTrack* track = trackOf(object)) track->setVolume(value.toFloat()); },
                   _track->getVolume(), volume, true);
}

void AudioTrackEdit::pushTrackValue(const QString& text, std::function<void(CampaignObjectBase*, const QVariant&)> setter, const QVariant& oldValue, const QVariant& newValue, bool mergeable)
{
    if(!_track)
        return;

    // The step makes the change when it is pushed (without a history it is only made)
    UndoObjectValue* step = new UndoObjectValue(_track, _track->getID(), text.arg(_track->getName()), setter, oldValue, newValue);
    step->setMergeable(mergeable);
    UndoSupport::push(getUndoStack(), step);
}

/*
void AudioTrackEdit::unclick()
{
    emit playChanged(false);
}
*/
