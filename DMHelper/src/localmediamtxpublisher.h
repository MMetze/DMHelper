#ifndef LOCALMEDIAMTXPUBLISHER_H
#define LOCALMEDIAMTXPUBLISHER_H

#include "istreampublisher.h"

// Publishes to the MediaMTX sidecar on this PC: MPEG-TS over UDP on localhost,
// watched at http://<LAN address>:<HTTP port>/<path>.
class LocalMediaMtxPublisher : public IStreamPublisher
{
public:
    LocalMediaMtxPublisher(const QString& lanAddress, quint16 httpPort, quint16 sourcePort, const QString& pathName);

    virtual StreamPublishTarget target() const override;
    virtual QString viewerUrl() const override;

private:
    QString _lanAddress;
    quint16 _httpPort;
    quint16 _sourcePort;
    QString _pathName;
};

#endif // LOCALMEDIAMTXPUBLISHER_H
