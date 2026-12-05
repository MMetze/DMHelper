#ifndef STREAMNETWORKADDRESS_H
#define STREAMNETWORKADDRESS_H

#include <QHostAddress>
#include <QList>
#include <QNetworkInterface>
#include <QString>

// A network interface as seen by the ranking logic. Kept free of
// QNetworkInterface so the ranking can be tested with made-up adapters.
struct StreamNetworkCandidate
{
    QString name;               // QNetworkInterface::name()
    QString humanReadableName;  // QNetworkInterface::humanReadableName()
    QNetworkInterface::InterfaceType type = QNetworkInterface::Unknown;
    bool isUp = false;
    bool isRunning = false;
    bool isLoopback = false;
    QList<QHostAddress> ipv4Addresses;
};

// One usable address on one interface, after ranking.
struct StreamNetworkChoice
{
    QString interfaceName;
    QString humanReadableName;
    QHostAddress address;
    bool isVirtual = false;
    bool isPrivate = false;
};

class StreamNetworkAddress
{
public:
    // All interfaces of this machine.
    static QList<StreamNetworkCandidate> systemCandidates();

    // Usable IPv4 addresses (up, running, not loopback, not link-local), best first:
    // real adapters before virtual/VPN ones, private ranges before others.
    static QList<StreamNetworkChoice> rank(const QList<StreamNetworkCandidate>& candidates);

    // Index into ranked of the address to use: the remembered interface if present,
    // otherwise the first entry. -1 if ranked is empty.
    static int pick(const QList<StreamNetworkChoice>& ranked, const QString& rememberedInterfaceName);

    // True when the DM should choose: more than one real (non-virtual) interface
    // remains and none matches the remembered name.
    static bool needsUserChoice(const QList<StreamNetworkChoice>& ranked, const QString& rememberedInterfaceName);

    static bool isVirtualAdapter(const StreamNetworkCandidate& candidate);
    static bool isPrivateIPv4(const QHostAddress& address);

    // http://<host>:<port>/<path>
    static QString buildViewerUrl(const QString& host, quint16 port, const QString& path);
};

#endif // STREAMNETWORKADDRESS_H
