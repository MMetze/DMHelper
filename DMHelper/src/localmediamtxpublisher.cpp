#include "localmediamtxpublisher.h"
#include "mediamtxconfig.h"
#include "streamnetworkaddress.h"

LocalMediaMtxPublisher::LocalMediaMtxPublisher(const QString& lanAddress, quint16 httpPort, quint16 sourcePort, const QString& pathName) :
    _lanAddress(lanAddress),
    _httpPort(httpPort),
    _sourcePort(sourcePort),
    _pathName(pathName)
{
}

StreamPublishTarget LocalMediaMtxPublisher::target() const
{
    StreamPublishTarget result;
    result.transport = StreamTransport_UdpMpegTs;
    result.host = QString::fromLatin1(MediaMtxConfig::LOCALHOST_ADDRESS);
    result.port = _sourcePort;
    return result;
}

QString LocalMediaMtxPublisher::viewerUrl() const
{
    return StreamNetworkAddress::buildViewerUrl(_lanAddress, _httpPort, _pathName);
}
