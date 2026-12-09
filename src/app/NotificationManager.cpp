#include "NotificationManager.h"

#include <QVariantMap>

NotificationManager::NotificationManager(QObject *parent)
    : QObject(parent)
{
}

void NotificationManager::showToast(const QString &message, const QString &severity, int durationMs)
{
    const int id = m_nextId++;
    QVariantMap item;
    item.insert(QStringLiteral("id"), id);
    item.insert(QStringLiteral("message"), message);
    item.insert(QStringLiteral("severity"), severity);

    m_toasts.append(item);
    emit toastsChanged();

    if (durationMs > 0) {
        QTimer::singleShot(durationMs, this, [this, id]() {
            dismissToast(id);
        });
    }
}

void NotificationManager::dismissToast(int toastId)
{
    for (int i = 0; i < m_toasts.size(); ++i) {
        if (m_toasts.at(i).toMap().value(QStringLiteral("id")).toInt() == toastId) {
            m_toasts.removeAt(i);
            emit toastsChanged();
            return;
        }
    }
}

void NotificationManager::showBanner(const QString &message, const QString &severity)
{
    if (m_bannerVisible && m_bannerMessage == message && m_bannerSeverity == severity) {
        return;
    }
    m_bannerVisible = true;
    m_bannerMessage = message;
    m_bannerSeverity = severity;
    emit bannerChanged();
}

void NotificationManager::clearBanner()
{
    if (!m_bannerVisible) {
        return;
    }
    m_bannerVisible = false;
    m_bannerMessage.clear();
    emit bannerChanged();
}
