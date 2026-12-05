#ifndef ISTREAMPUBLISHER_H
#define ISTREAMPUBLISHER_H

#include <QString>

enum StreamTransport
{
    StreamTransport_UdpMpegTs = 0,  // MPEG-TS over UDP to a local MediaMTX
    StreamTransport_UdpRtp          // RTP over UDP (fallback)
    // Later: StreamTransport_Srt, StreamTransport_Whip for a self-hosted relay
};

// Where the encoder sends its output.
struct StreamPublishTarget
{
    StreamTransport transport = StreamTransport_UdpMpegTs;
    QString host;
    quint16 port = 0;
    QString streamId;               // relay transports only
    QString passphrase;             // relay transports only
};

class IStreamPublisher
{
public:
    virtual ~IStreamPublisher() = default;
    virtual StreamPublishTarget target() const = 0;
    // The address viewers open.
    virtual QString viewerUrl() const = 0;
};

#endif // ISTREAMPUBLISHER_H
