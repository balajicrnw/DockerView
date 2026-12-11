#pragma once

#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

namespace Docker {

struct DockerError {
    int statusCode = 0;
    QString message;
    bool isSocketError = false;
    bool isPermissionError = false;

    bool hasError() const { return !message.isEmpty() || statusCode >= 400; }
};

struct EngineInfo {
    bool connected = false;
    QString version;
    QString apiVersion;
    QString os;
    QString architecture;
    QString kernelVersion;
    QString dockerRootDir;
    int containersTotal = 0;
    int containersRunning = 0;
    int containersPaused = 0;
    int containersStopped = 0;
    int imagesCount = 0;
    int cpuCount = 0;
    qint64 memoryTotalBytes = 0;
};

struct ContainerSummary {
    QString id;
    QString shortId;
    QString name;
    QString image;
    QString state;   // running, exited, paused, created, restarting, dead
    QString status;  // e.g. "Up 2 hours"
    qint64 created = 0;
    QString portsText;
    QString composeProject;
    QString composeService;
    QString composeConfigFiles;
    QString composeWorkingDir;
    double cpuPercent = 0.0;
    qint64 memUsageBytes = 0;
    qint64 memLimitBytes = 0;
};

struct ImageSummary {
    QString id;
    QString shortId;
    QString repository;
    QString tag;
    qint64 sizeBytes = 0;
    qint64 created = 0;
    int containers = 0;
};

struct VolumeSummary {
    QString name;
    QString driver;
    QString mountpoint;
    QString scope;
    QString createdAt;
    bool inUse = false;
};

struct NetworkSummary {
    QString id;
    QString shortId;
    QString name;
    QString driver;
    QString scope;
    bool internal = false;
    QStringList connectedContainers;
};

struct LogLine {
    QString stream;    // "stdout" | "stderr" | "system"
    QString timestamp; // ISO or formatted timestamp if present
    QString text;      // Plain text (ANSI codes stripped)
    QString richText;  // HTML-formatted text with ANSI colors & styles
};

} // namespace Docker
