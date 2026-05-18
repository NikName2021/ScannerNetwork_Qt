#include "NetworkScanner.h"
#include <QProcess>
#include <QTcpSocket>
#include <QDebug>
#include <QRegularExpression>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QCoreApplication>

namespace {
QString getEnvValue(const QString &key, const QString &defaultValue = "") {
    QByteArray envVal = qgetenv(key.toLocal8Bit());
    if (!envVal.isEmpty()) {
        return QString::fromLocal8Bit(envVal);
    }

    QStringList paths = {
        QDir::current().filePath(".env"),
        QDir(QCoreApplication::applicationDirPath()).filePath(".env")
    };

    for (const QString &path : paths) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            QTextStream in(&file);
            while (!in.atEnd()) {
                QString line = in.readLine().trimmed();
                if (line.isEmpty() || line.startsWith('#')) continue;
                int eqIdx = line.indexOf('=');
                if (eqIdx > 0) {
                    QString k = line.left(eqIdx).trimmed();
                    QString v = line.mid(eqIdx + 1).trimmed();
                    if ((v.startsWith('"') && v.endsWith('"')) ||
                        (v.startsWith('\'') && v.endsWith('\''))) {
                        v = v.mid(1, v.length() - 2);
                    }
                    if (k == key) {
                        return v;
                    }
                }
            }
        }
    }
    return defaultValue;
}
}

NetworkScanner::NetworkScanner(QObject *parent) : QObject(parent) {}

void NetworkScanner::startScan(const QString &input) {
    m_abort = false;

    QString baseIp;
    int start = 1;
    int end   = 254;
    bool singleHost = false;

    if (input.contains('-')) {
        QStringList rangeParts = input.split('-');
        QString startIp  = rangeParts[0].trimmed();
        QString endPart  = rangeParts[1].trimmed();

        QStringList startOctets = startIp.split('.');
        if (startOctets.size() == 4) {
            baseIp = QString("%1.%2.%3").arg(startOctets[0]).arg(startOctets[1]).arg(startOctets[2]);
            start  = startOctets[3].toInt();

            if (endPart.contains('.')) {
                QStringList endOctets = endPart.split('.');
                if (endOctets.size() == 4) end = endOctets[3].toInt();
            } else {
                end = endPart.toInt();
            }
        }
        emit logMessage(QString("--- Сканирование диапазона: %1.%2 - %3 ---").arg(baseIp).arg(start).arg(end));
    } else {
        QStringList parts = input.split('.');
        singleHost = (parts.size() == 4);
        baseIp = input;
        if (singleHost) {
            start = 0; end = 0;
            emit logMessage(QString("--- Сканирование одного узла: %1 ---").arg(baseIp));
        } else {
            start = 1; end = 254;
            emit logMessage(QString("--- Запуск сканирования сети %1.x ---").arg(baseIp));
        }
    }

    if (baseIp.isEmpty() && !singleHost) {
        emit logMessage("Ошибка: Неверный формат IP или диапазона.");
        emit scanFinished();
        return;
    }

    const int total = std::max(1, end - start);
    int foundCount  = 0;

    for (int i = start; i <= end; ++i) {
        if (m_abort) break;

        QString ip = singleHost ? baseIp : QString("%1.%2").arg(baseIp).arg(i);

        if (!singleHost && i % 10 == 0) {
            emit logMessage(QString("Проверка диапазона: %1 ...").arg(ip));
        }

        if (ping(ip)) {
            foundCount++;
            emit logMessage(QString("[+] Устройство %1 отвечает на пинг!").arg(ip));
            emit logMessage(QString("  > Глубокое сканирование %1...").arg(ip));

            NodeData data;
            if (m_useNmap) {
                data = scanWithNmap(ip);
            } else {
                data.ip      = ip;
                data.isAlive = true;
                data.openPorts = scanPorts(ip);
            }

            if (!data.openPorts.isEmpty()) {
                emit logMessage(QString("  > Найдено портов: %1").arg(data.openPorts.size()));
                if (!data.serviceDetails.isEmpty()) {
                    emit logMessage("  > Сервисы:\n" + data.serviceDetails);
                }
            }

            if (data.hostname.isEmpty()) {
                if (data.openPorts.isEmpty()) {
                    data.hostname = "Workstation";
                } else if (data.openPorts.contains(80) || data.openPorts.contains(443)) {
                    data.hostname = "Web Server / Router";
                } else {
                    data.hostname = "Network Device";
                }
            }

            emit nodeDiscovered(data);
        }

        if (!singleHost) {
            emit scanProgress(((i - start) * 100) / total);
        } else {
            emit scanProgress(100);
        }

    }

    emit scanProgress(100);
    emit logMessage(QString("--- Сканирование завершено. Найдено устройств: %1 ---").arg(foundCount));
    emit scanFinished();
}

void NetworkScanner::stopScan() {
    m_abort = true;
}

bool NetworkScanner::ping(const QString &ip) {
    QProcess pingProcess;
    QStringList arguments;

#ifdef Q_OS_WIN
    arguments << "-n" << "1" << "-w" << "400" << ip;
#else
    arguments << "-c" << "1" << "-W" << "1" << ip;
#endif

    pingProcess.start("ping", arguments);
    pingProcess.waitForFinished(1200);
    return pingProcess.exitCode() == 0;
}

QVector<int> NetworkScanner::scanPorts(const QString &ip) {
    QVector<int> ports = {21, 22, 23, 25, 53, 80, 110, 139, 443, 445, 1433, 3306, 3389, 5432, 6379, 8080, 27017};
    QVector<int> openPorts;

    for (int port : ports) {
        QTcpSocket socket;
        socket.connectToHost(ip, port);
        if (socket.waitForConnected(100)) {
            openPorts.append(port);
            emit logMessage(QString("    [!] Обнаружен открытый порт: %1").arg(port));
            socket.disconnectFromHost();
        }
    }
    return openPorts;
}

NodeData NetworkScanner::scanWithNmap(const QString &ip) {
    NodeData data;
    data.ip      = ip;
    data.isAlive = true;

    QProcess nmap;
    QString envNmapPath = getEnvValue("NMAP_PATH");
    QString nmapPath = "nmap";
    if (!envNmapPath.isEmpty()) {
        nmapPath = envNmapPath;
    } else if (QFile::exists("/opt/homebrew/bin/nmap")) {
        nmapPath = "/opt/homebrew/bin/nmap";
    } else if (QFile::exists("/usr/local/bin/nmap")) {
        nmapPath = "/usr/local/bin/nmap";
    }

    emit logMessage(QString("  [Запуск]: %1 -sV -F -T4 %2").arg(nmapPath).arg(ip));
    nmap.start(nmapPath, {"-sV", "-F", "-T4", "--host-timeout", "20s", ip});

    if (!nmap.waitForStarted()) {
        emit logMessage("  [!] Ошибка: Команда nmap не запустилась.");
        return data;
    }
    if (!nmap.waitForFinished(30000)) {
        emit logMessage("  [!] Ошибка: Nmap превысил лимит времени.");
        nmap.kill();
    }

    const QString output      = nmap.readAllStandardOutput();
    const QString errorOutput = nmap.readAllStandardError();

    if (output.isEmpty()) {
        emit logMessage("  [?] Nmap не вернул данных. Ошибка: " + errorOutput);
    }

    static const QRegularExpression hostnameRe(
        R"(Nmap scan report for (?:(\S+)\s+\([\d.]+\)|(\S+)))"
    );
    static const QRegularExpression portRe(
        R"(\s*(\d+)/tcp\s+open\s+\S+\s*(.*))"
    );

    for (const QString &line : output.split('\n')) {
        if (line.contains("Nmap scan report for")) {
            QRegularExpressionMatch m = hostnameRe.match(line);
            if (m.hasMatch()) {
                data.hostname = m.captured(1).isEmpty() ? m.captured(2) : m.captured(1);
            }
        }
        if (line.contains("/tcp") && line.contains("open")) {
            emit logMessage("    PORT: " + line.trimmed());
            QRegularExpressionMatch m = portRe.match(line);
            if (m.hasMatch()) {
                int port = m.captured(1).toInt();
                data.openPorts << port;
                if (!m.captured(2).isEmpty()) {
                    data.serviceDetails += QString("    [%1] %2\n").arg(port).arg(m.captured(2).trimmed());
                }
            }
        }
    }

    if (data.hostname.isEmpty()) data.hostname = "Host " + ip;
    return data;
}

void NetworkScanner::pingHost(const QString &ip) {
    emit logMessage(QString("<font color='cyan'>[Ping] → %1 ...</font>").arg(ip));
    if (ping(ip)) {
        emit logMessage(QString("<font color='#00ff00'>[Ping] ✓ %1 отвечает</font>").arg(ip));
    } else {
        emit logMessage(QString("<font color='red'>[Ping] ✗ %1 не отвечает</font>").arg(ip));
    }
}
