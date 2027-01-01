#include "ribbontabaudio.h"
#include "dmconstants.h"
#include "dmhstyle.h"
#include "audiotrack.h"
#include "ui_ribbontabaudio.h"
#include <QtMath>

// The volume slider's steps for a volume of 0..1
static constexpr float VOLUME_SLIDER_STEPS = 100.f;

RibbonTabAudio::RibbonTabAudio(QWidget *parent) :
    RibbonFrame(parent),
    ui(new Ui::RibbonTabAudio),
    _trackType(DMHelper::AudioType_File),
    _trackStatus(AudioTrack::AudioTrackStatus_Stop)
{
    ui->setupUi(this);

    connect(ui->btnPlay, &QPushButton::clicked, this, &RibbonTabAudio::playClicked);
    connect(ui->btnPause, &QPushButton::clicked, this, &RibbonTabAudio::pauseClicked);
    connect(ui->btnStop, &QPushButton::clicked, this, &RibbonTabAudio::stopClicked);
    connect(ui->btnRepeat, &QPushButton::clicked, this, &RibbonTabAudio::repeatClicked);
    connect(ui->btnMute, &QPushButton::clicked, this, [this](bool checked)
            {
                ui->btnMute->setIcon(checked ? QIcon(":/img/data/icon_volumeoff.png") : QIcon(":/img/data/icon_volumeon.png"));
                emit muteClicked(checked);
            });
    connect(ui->sliderVolume, &QAbstractSlider::valueChanged, this, &RibbonTabAudio::handleVolumeChanged);

    setTrackType(_trackType);
}

RibbonTabAudio::~RibbonTabAudio()
{
    delete ui;
}

void RibbonTabAudio::setTrackType(int type)
{
    if(type == _trackType)
        return;

    _trackType = type;

    switch(_trackType)
    {
        case DMHelper::AudioType_Syrinscape:
            ui->lblAudioType->setPixmap(DMHStyle::themedPixmap(QString(":/img/data/icon_syrinscape.png")));
            ui->btnRepeat->setEnabled(false);
            ui->btnMute->setEnabled(false);
            ui->sliderVolume->setEnabled(false);
            break;
        case DMHelper::AudioType_Youtube:
            ui->lblAudioType->setPixmap(DMHStyle::themedPixmap(QString(":/img/data/icon_playerswindow.png")));
            ui->btnRepeat->setEnabled(true);
            ui->btnMute->setEnabled(true);
            ui->sliderVolume->setEnabled(true);
            break;
        case DMHelper::AudioType_File:
        default:
            ui->lblAudioType->setPixmap(DMHStyle::themedPixmap(QString(":/img/data/icon_soundboard.png")));
            ui->btnRepeat->setEnabled(true);
            ui->btnMute->setEnabled(true);
            ui->sliderVolume->setEnabled(true);
            break;
    }

    updateButtonStatus();
}

void RibbonTabAudio::setTrackStatus(int status)
{
    if(status == _trackStatus)
        return;

    _trackStatus = status;

    updateButtonStatus();
}

void RibbonTabAudio::setRepeat(bool checked)
{
    if(ui->btnRepeat->isChecked() == checked)
        return;

    ui->btnRepeat->setChecked(checked);
}

void RibbonTabAudio::setMute(bool checked)
{
    if(ui->btnMute->isChecked() == checked)
        return;

    ui->btnMute->setIcon(checked ? QIcon(":/img/data/icon_volumeoff.png") : QIcon(":/img/data/icon_volumeon.png"));
    ui->btnMute->setChecked(checked);
}

void RibbonTabAudio::setVolume(float volume)
{
    // Rounded, not cut off: showing a volume of 0.57 must not move the slider to 56 (and change the track)
    ui->sliderVolume->setValue(qRound(volume * VOLUME_SLIDER_STEPS));
}

void RibbonTabAudio::handleVolumeChanged(int volume)
{
    emit volumeChanged(static_cast<float>(volume) / VOLUME_SLIDER_STEPS);
}

void RibbonTabAudio::showEvent(QShowEvent *event)
{
    RibbonFrame::showEvent(event);

    int frameHeight = height();

    int iconDim = getIconSize(frameHeight, frameHeight);
    setWidgetSize(*ui->lblAudioType, iconDim, iconDim);

    setLineHeight(*ui->line_2, frameHeight);
    setStandardButtonSize(*ui->btnPlay, frameHeight);
    setStandardButtonSize(*ui->btnPause, frameHeight);
    setStandardButtonSize(*ui->btnStop, frameHeight);
    setLineHeight(*ui->line, frameHeight);
    setStandardButtonSize(*ui->btnRepeat, frameHeight);
    setStandardButtonSize(*ui->btnMute, frameHeight);
}

void RibbonTabAudio::updateButtonStatus()
{
    switch(_trackStatus)
    {
    case AudioTrack::AudioTrackStatus_Stop:
        ui->btnPlay->setEnabled(true);
        ui->btnPause->setEnabled(false);
        ui->btnStop->setEnabled(false);
        break;
    case AudioTrack::AudioTrackStatus_Play:
        ui->btnPlay->setEnabled(false);
        ui->btnPause->setEnabled(_trackType == DMHelper::AudioType_File);
        ui->btnStop->setEnabled((_trackType != DMHelper::AudioType_Syrinscape) && (_trackType != DMHelper::AudioType_SyrinscapeOnline));
        break;
    case AudioTrack::AudioTrackStatus_Pause:
        ui->btnPlay->setEnabled(true);
        ui->btnPause->setEnabled(false);
        ui->btnStop->setEnabled(true);
        break;
    default:
        break;
    }

}
