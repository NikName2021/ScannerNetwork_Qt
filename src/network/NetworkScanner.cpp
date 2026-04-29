#include "NetworkScanner.h"
#include <QProcess>
#include <QTcpSocket>
#include <QDebug>
#include <QCoreApplication>
#include <QRegularExpression>
#include <QFile>

NetworkScanner::NetworkScanner(QObject *parent) : QObject(parent), m_abort(false) {}

void NetworkScanner::startScan(const QString &input) {
    m_abort = false;
    
    QString baseIp;
    int start = 1;
    int end = 254;
    bool singleHost = false;

    // Парсинг диапазона (напр. 192.168.1.10-50 или 192.168.1.1-192.168.1.254)
    if (input.contains('-')) {
        QStringList rangeParts = input.split('-');
        QString startIp = rangeParts[0].trimmed();
        QString endPart = rangeParts[1].trimmed();

        QStringList startOctets = startIp.split('.');
        if (startOctets.size() == 4) {
            baseIp = QString("%1.%2.%3").arg(startOctets[0]).arg(startOctets[1]).arg(startOctets[2]);
            start = startOctets[3].toInt();
            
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

    int foundCount = 0;

    for (int i = start; i <= end; ++i) {
        if (m_abort) break;

        QString ip = singleHost ? baseIp : QString("%1.%2").arg(baseIp).arg(i);
        
        // Пишем в лог каждые 10 адресов, чтобы не спамить, но показывать прогресс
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
                data.ip = ip;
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
            emit scanProgress((i * 100) / 254);
        } else {
            emit scanProgress(100);
        }
        
        QCoreApplication::processEvents();
    }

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
    // Расширенный список популярных портов
    QVector<int> ports = {21, 22, 23, 25, 53, 80, 110, 139, 443, 445, 1433, 3306, 3389, 5432, 6379, 8080, 27017};
    QVector<int> openPorts;

    for (int port : ports) {
        QTcpSocket socket;
        socket.connectToHost(ip, port);
        
        // Ждем 100мс — для локальной сети этого достаточно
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
    data.ip = ip;
    data.isAlive = true;

    QProcess nmap;
    QString nmapPath = "nmap"; // По умолчанию
    
    // Проверка типичных путей для macOS (Homebrew)
    if (QFile::exists("/opt/homebrew/bin/nmap")) nmapPath = "/opt/homebrew/bin/nmap";
    else if (QFile::exists("/usr/local/bin/nmap")) nmapPath = "/usr/local/bin/nmap";

    emit logMessage(QString("  [Запуск]: %1 -sV -F -T4 %2").arg(nmapPath).arg(ip));
    
    nmap.start(nmapPath, {"-sV", "-F", "-T4", "--host-timeout", "20s", ip});
    
    if (!nmap.waitForStarted()) {
        emit logMessage("  [!] Ошибка: Команда nmap не запустилась. Проверьте путь.");
        return data; 
    }

    if (!nmap.waitForFinished(30000)) {
        emit logMessage("  [!] Ошибка: Nmap работал слишком долго и был прерван.");
        nmap.kill();
    }

    QString output = nmap.readAllStandardOutput();
    QString errorOutput = nmap.readAllStandardError();
    
    if (output.isEmpty()) {
        emit logMessage("  [?] Nmap не вернул данных. Ошибка: " + errorOutput);
    }
    
    QStringList lines = output.split('\n');
    for (const QString &line : lines) {
        // Выводим все строки, содержащие информацию о портах для отладки
        if (line.contains("/tcp") || line.contains("SERVICE")) {
            emit logMessage("    DEBUG: " + line.trimmed());
        }
        // Парсим открытые порты (формат: 80/tcp open http Apache httpd 2.4.41)
        if (line.contains("/tcp") && line.contains("open")) {
            QStringList parts = line.split(QRegularExpression("\\s+"), Qt::SkipEmptyParts);
            if (parts.size() >= 1) {
                int port = parts[0].split('/')[0].toInt();
                data.openPorts << port;
                
                // Собираем инфо о сервисах для лога/тултипа
                if (parts.size() >= 3) {
                    data.serviceDetails += QString("    [%1] %2\n").arg(port).arg(parts.mid(2).join(' '));
                }
            }
        }
        
        // Попытка вытянуть Hostname
        if (line.contains("Nmap scan report for")) {
            QStringList parts = line.split(' ');
            if (parts.size() > 4) data.hostname = parts[4];
        }
    }

    if (data.hostname.isEmpty()) data.hostname = "Host " + ip;

    return data;
}
