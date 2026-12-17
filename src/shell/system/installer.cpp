// SPDX-License-Identifier: GPL-3.0-or-later
#include "installer.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>

#include <array>
#include <utility>

using namespace Qt::StringLiterals;

namespace {

// Where the install's time goes: copying the system is nearly all of it.
struct Phase {
    QLatin1StringView name;
    int weight;
};
constexpr std::array phases {
    Phase { "encrypt_credentials"_L1, 2 },
    Phase { "install_partitions"_L1, 85 },
    Phase { "mount_partitions"_L1, 2 },
    Phase { "install_kernel"_L1, 6 },
    Phase { "install_bootloader"_L1, 3 },
    Phase { "unmount_partitions"_L1, 2 },
};

QString size(qint64 bytes)
{
    // As drive makers count: 1 GB is 1000 MB.
    return QLocale().formattedDataSize(bytes, 0, QLocale::DataSizeSIFormat);
}

} // namespace

Installer::Installer(QObject *parent)
    : QObject(parent)
    , m_socketPath(u"/run/systemd/io.systemd.SysInstall"_s)
{
}

bool Installer::startedToInstall(const QByteArray &cmdline)
{
    return cmdline.simplified().split(' ').contains("hearth.installer");
}

void Installer::call(const QString &method, const QJsonObject &parameters, const Reply &onReply,
    const std::function<void()> &done)
{
    if (m_socket) {
        m_socket->abort();
        m_socket->deleteLater();
    }
    auto *socket = new QLocalSocket(this);
    m_socket = socket;
    auto buffer = std::make_shared<QByteArray>();
    connect(socket, &QLocalSocket::readyRead, this, [this, socket, buffer, onReply, done] {
        buffer->append(socket->readAll());
        // Each message ends in a zero byte.
        qsizetype end = 0;
        while ((end = buffer->indexOf('\0')) >= 0) {
            const QJsonObject message = QJsonDocument::fromJson(buffer->left(end)).object();
            buffer->remove(0, end + 1);
            if (message.contains("error"_L1)) {
                const QJsonObject details = message.value("parameters"_L1).toObject();
                const QString errno_ = details.value("errnoName"_L1).toString();
                socket->disconnectFromServer();
                Q_EMIT failed(message.value("error"_L1).toString()
                    + (errno_.isEmpty() ? QString() : u' ' + errno_));
                return;
            }
            onReply(message.value("parameters"_L1).toObject());
            if (!message.value("continues"_L1).toBool()) {
                socket->disconnectFromServer();
                done();
                return;
            }
        }
    });
    connect(
        socket, &QLocalSocket::errorOccurred, this, [this, socket](QLocalSocket::LocalSocketError) {
            if (socket == m_socket && socket->error() != QLocalSocket::PeerClosedError) {
                Q_EMIT failed(socket->errorString());
            }
        });
    connect(socket, &QLocalSocket::connected, this, [socket, method, parameters] {
        const QJsonObject message { { u"method"_s, method }, { u"parameters"_s, parameters },
            { u"more"_s, true } };
        socket->write(QJsonDocument(message).toJson(QJsonDocument::Compact) + '\0');
    });
    socket->connectToServer(m_socketPath);
}

void Installer::listDrives()
{
    auto found = std::make_shared<QVariantList>();
    call(
        u"io.systemd.SysInstall.ListCandidateDevices"_s,
        { { u"definitions"_s, QJsonArray { u"/usr/lib/repart.sysinstall.d"_s } } },
        [found](const QJsonObject &drive) {
            if (!drive.contains("node"_L1)) {
                return;
            }
            const QString vendor = drive.value("vendor"_L1).toString().trimmed();
            const QString model = drive.value("model"_L1).toString().trimmed();
            QString name = QStringList { vendor, model }.join(u' ').trimmed();
            if (name.isEmpty()) {
                name = drive.value("node"_L1).toString();
            }
            found->append(QVariantMap {
                { u"node"_s, drive.value("node"_L1).toString() },
                { u"name"_s, name },
                { u"size"_s, size(drive.value("sizeBytes"_L1).toInteger()) },
                // The install erases the drive, so one that's merely full fits.
                { u"fits"_s, drive.value("fit"_L1).toString() != "disk_too_small"_L1 },
                { u"minimum"_s, size(drive.value("minimalSizeBytes"_L1).toInteger()) },
            });
        },
        [this, found] {
            m_drives = std::move(*found);
            Q_EMIT drivesChanged();
            Q_EMIT listed();
        });
}

// The boot file updates bring (hearth_VERSION.efi), on the stick's boot
// partition. Not the install boot file the stick started from
// (hearth-installer_VERSION.efi): sysinstall would copy that one, and the box's
// boot menu would offer "Install Hearth". Named from the running version: only
// root may look inside the boot partition.
QString Installer::bootFile() const
{
    QFile release(m_root + u"usr/lib/os-release"_s);
    if (!release.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return { };
    }
    while (!release.atEnd()) {
        const QString line = QString::fromUtf8(release.readLine()).trimmed();
        if (line.startsWith("IMAGE_VERSION="_L1)) {
            QString version = line.mid(14);
            version.remove(u'"');
            version.remove(u'\'');
            if (!version.isEmpty()) {
                return m_root + u"boot/EFI/Linux/hearth_"_s + version + u".efi"_s;
            }
        }
    }
    return { };
}

void Installer::install(const QString &node)
{
    setProgress(0);
    const QString kernel = bootFile();
    if (kernel.isEmpty()) {
        Q_EMIT failed(u"No image version: not running from the stick"_s);
        return;
    }
    call(
        u"io.systemd.SysInstall.Run"_s,
        { { u"node"_s, node },
            { u"definitions"_s, QJsonArray { u"/usr/lib/repart.sysinstall.d"_s } },
            { u"erase"_s, true }, { u"kernelImagePath"_s, kernel },
            // So the box's firmware starts from the drive.
            { u"variables"_s, true } },
        [this](const QJsonObject &step) {
            const QString phase = step.value("phase"_L1).toString();
            int before = 0;
            for (const Phase &each : phases) {
                if (each.name == phase) {
                    const int within = step.value("progress"_L1).toInt();
                    setProgress(before + each.weight * within / 100);
                    return;
                }
                before += each.weight;
            }
        },
        [this] {
            setProgress(100);
            Q_EMIT installed();
        });
}

void Installer::setProgress(int progress)
{
    if (progress != m_progress) {
        m_progress = progress;
        Q_EMIT progressChanged();
    }
}
