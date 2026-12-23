#ifndef MEDIAMTXCONFIG_H
#define MEDIAMTXCONFIG_H

#include <QString>

// Settings that vary per sharing session. Everything else in the generated
// MediaMTX configuration is fixed (see dev/specs/mediamtx-network-share.md).
struct MediaMtxConfigSettings
{
    QString lanAddress;     // IPv4 announced to viewers (webrtcAdditionalHosts)
    // MediaMTX's own WebRTC HTTP server (WHEP). DMHelper's table server owns the LAN address
    // and forwards WHEP to it (dev/specs/viewer-interaction.md), so by default it listens on
    // 127.0.0.1 only and the port is picked at start (0 = choose a free local port).
    quint16 httpPort;
    bool httpLocalOnly = true;
    quint16 icePort;        // WebRTC ICE, UDP and TCP (stays on the LAN: the video flows here)
    quint16 apiPort;        // control API, bound to 127.0.0.1 only
    quint16 sourcePort;     // local UDP port that receives DMHelper's MPEG-TS
    QString pathName;       // stream path, e.g. "table"
    QString bindAddress;    // empty: WebRTC listens on all interfaces; set (e.g. 127.0.0.1) for local-only tests
    int udpReadBufferBytes = 0;   // receive buffer for the UDP source; 0 = OS default (defaultSettings() sets it)
};

class MediaMtxConfig
{
public:
    // The share port viewers open (now served by DMHelper's table server, not MediaMTX)
    static constexpr quint16 DEFAULT_HTTP_PORT = 8889;
    static constexpr quint16 DEFAULT_ICE_PORT = 8189;
    // Receive buffer for the local UDP source. The OS default (64 KB on Windows) overflows on
    // the bursts of a 1080p keyframe and lost about 35 % of the stream in testing; 4 MB stays
    // within macOS's default socket buffer limit.
    static constexpr int DEFAULT_UDP_READ_BUFFER_BYTES = 4 * 1024 * 1024;
    static const char* const DEFAULT_PATH_NAME;
    static const char* const LOCALHOST_ADDRESS;

    static MediaMtxConfigSettings defaultSettings();

    // Returns the complete mediamtx.yml text for MediaMTX v1.22.1.
    static QString generate(const MediaMtxConfigSettings& settings);

    // Writes the generated configuration; creates the parent directory if needed.
    static bool writeToFile(const QString& filePath, const MediaMtxConfigSettings& settings, QString* errorMessage = nullptr);

    // The URL of the UDP source as MediaMTX reads it (udp+mpegts://127.0.0.1:<port>).
    static QString sourceUrl(quint16 sourcePort);
};

#endif // MEDIAMTXCONFIG_H
