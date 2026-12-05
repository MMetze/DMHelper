#include "streamnetworkaddress.h"
#include <QRegularExpression>
#include <QUrl>
#include <algorithm>

namespace
{
// Windows friendly names and descriptions of virtual, VPN and container adapters.
const char* const VIRTUAL_NAME_FRAGMENTS[] = {
    "vethernet", "hyper-v", "wsl", "virtualbox", "vmware", "docker", "tap-windows", "wintun",
    "wireguard", "tailscale", "zerotier", "nordlynx", "openvpn", "anyconnect", "globalprotect",
    "pangp", "fortinet", "forticlient", "vpn", "npcap", "loopback"
};

// Unix interface names (prefixes) of virtual, VPN and container adapters.
const QRegularExpression VIRTUAL_UNIX_NAME(QStringLiteral("^(tun|tap|utun|wg|veth|br-|docker|vmnet|vboxnet|virbr|zt|tailscale|ipsec|ppp|lxc|lxd|cni|flannel|awdl|llw|bridge|anpi|gif|stf)"),
                                           QRegularExpression::CaseInsensitiveOption);

// RFC 1918 private IPv4 ranges.
const QPair<QHostAddress, int> PRIVATE_SUBNETS[] = {
    QHostAddress::parseSubnet(QStringLiteral("10.0.0.0/8")),
    QHostAddress::parseSubnet(QStringLiteral("172.16.0.0/12")),
    QHostAddress::parseSubnet(QStringLiteral("192.168.0.0/16"))
};

// Link-local (APIPA) addresses are never reachable from another device's browser.
const QPair<QHostAddress, int> LINK_LOCAL_SUBNET = QHostAddress::parseSubnet(QStringLiteral("169.254.0.0/16"));
}

QList<StreamNetworkCandidate> StreamNetworkAddress::systemCandidates()
{
    QList<StreamNetworkCandidate> result;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for(const QNetworkInterface& networkInterface : interfaces)
    {
        StreamNetworkCandidate candidate;
        candidate.name = networkInterface.name();
        candidate.humanReadableName = networkInterface.humanReadableName();
        candidate.type = networkInterface.type();
        candidate.isUp = networkInterface.flags().testFlag(QNetworkInterface::IsUp);
        candidate.isRunning = networkInterface.flags().testFlag(QNetworkInterface::IsRunning);
        candidate.isLoopback = networkInterface.flags().testFlag(QNetworkInterface::IsLoopBack);
        const QList<QNetworkAddressEntry> entries = networkInterface.addressEntries();
        for(const QNetworkAddressEntry& entry : entries)
        {
            if(entry.ip().protocol() == QAbstractSocket::IPv4Protocol)
                candidate.ipv4Addresses.append(entry.ip());
        }
        result.append(candidate);
    }
    return result;
}

bool StreamNetworkAddress::isVirtualAdapter(const StreamNetworkCandidate& candidate)
{
    if((candidate.type == QNetworkInterface::Virtual) || (candidate.type == QNetworkInterface::Ppp))
        return true;

    if(VIRTUAL_UNIX_NAME.match(candidate.name).hasMatch())
        return true;

    const QString names = (candidate.name + QLatin1Char(' ') + candidate.humanReadableName).toLower();
    for(const char* fragment : VIRTUAL_NAME_FRAGMENTS)
    {
        if(names.contains(QLatin1String(fragment)))
            return true;
    }

    return false;
}

bool StreamNetworkAddress::isPrivateIPv4(const QHostAddress& address)
{
    for(const QPair<QHostAddress, int>& subnet : PRIVATE_SUBNETS)
    {
        if(address.isInSubnet(subnet))
            return true;
    }
    return false;
}

QList<StreamNetworkChoice> StreamNetworkAddress::rank(const QList<StreamNetworkCandidate>& candidates)
{
    QList<StreamNetworkChoice> result;
    for(const StreamNetworkCandidate& candidate : candidates)
    {
        if((!candidate.isUp) || (!candidate.isRunning) || (candidate.isLoopback))
            continue;

        const bool isVirtual = isVirtualAdapter(candidate);
        for(const QHostAddress& address : candidate.ipv4Addresses)
        {
            if((address.isLoopback()) || (address.isInSubnet(LINK_LOCAL_SUBNET)))
                continue;

            StreamNetworkChoice choice;
            choice.interfaceName = candidate.name;
            choice.humanReadableName = candidate.humanReadableName;
            choice.address = address;
            choice.isVirtual = isVirtual;
            choice.isPrivate = isPrivateIPv4(address);
            result.append(choice);
        }
    }

    // Real before virtual, then private before other addresses; otherwise keep the system order.
    std::stable_sort(result.begin(), result.end(), [](const StreamNetworkChoice& a, const StreamNetworkChoice& b) {
        if(a.isVirtual != b.isVirtual)
            return !a.isVirtual;
        if(a.isPrivate != b.isPrivate)
            return a.isPrivate;
        return false;
    });

    return result;
}

int StreamNetworkAddress::pick(const QList<StreamNetworkChoice>& ranked, const QString& rememberedInterfaceName)
{
    if(ranked.isEmpty())
        return -1;

    if(!rememberedInterfaceName.isEmpty())
    {
        for(int i = 0; i < ranked.count(); ++i)
        {
            if(ranked.at(i).interfaceName == rememberedInterfaceName)
                return i;
        }
    }

    return 0;
}

bool StreamNetworkAddress::needsUserChoice(const QList<StreamNetworkChoice>& ranked, const QString& rememberedInterfaceName)
{
    QStringList realInterfaces;
    for(const StreamNetworkChoice& choice : ranked)
    {
        if(!rememberedInterfaceName.isEmpty() && (choice.interfaceName == rememberedInterfaceName))
            return false;
        if((!choice.isVirtual) && (!realInterfaces.contains(choice.interfaceName)))
            realInterfaces.append(choice.interfaceName);
    }

    return realInterfaces.count() > 1;
}

QString StreamNetworkAddress::buildViewerUrl(const QString& host, quint16 port, const QString& path)
{
    QUrl url;
    url.setScheme(QStringLiteral("http"));
    url.setHost(host);
    url.setPort(port);
    url.setPath(QLatin1Char('/') + path);
    return url.toString();
}
