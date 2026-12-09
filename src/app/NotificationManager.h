#pragma once

#include <QObject>
#include <QVariantList>
#include <QTimer>

class NotificationManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList toasts READ toasts NOTIFY toastsChanged)
    Q_PROPERTY(bool bannerVisible READ bannerVisible NOTIFY bannerChanged)
    Q_PROPERTY(QString bannerMessage READ bannerMessage NOTIFY bannerChanged)
    Q_PROPERTY(QString bannerSeverity READ bannerSeverity NOTIFY bannerChanged)

public:
    explicit NotificationManager(QObject *parent = nullptr);

    QVariantList toasts() const { return m_toasts; }
    bool bannerVisible() const { return m_bannerVisible; }
    QString bannerMessage() const { return m_bannerMessage; }
    QString bannerSeverity() const { return m_bannerSeverity; }

    Q_INVOKABLE void showToast(const QString &message, const QString &severity = QStringLiteral("info"), int durationMs = 3500);
    Q_INVOKABLE void dismissToast(int toastId);

    Q_INVOKABLE void showBanner(const QString &message, const QString &severity = QStringLiteral("error"));
    Q_INVOKABLE void clearBanner();

signals:
    void toastsChanged();
    void bannerChanged();

private:
    QVariantList m_toasts;
    int m_nextId = 1;
    bool m_bannerVisible = false;
    QString m_bannerMessage;
    QString m_bannerSeverity = QStringLiteral("info");
};
