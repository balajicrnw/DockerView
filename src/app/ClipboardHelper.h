#pragma once

#include <QClipboard>
#include <QGuiApplication>
#include <QObject>

class ClipboardHelper : public QObject
{
    Q_OBJECT
public:
    explicit ClipboardHelper(QObject *parent = nullptr) : QObject(parent) {}

    Q_INVOKABLE bool copyText(const QString &text)
    {
        QClipboard *cb = QGuiApplication::clipboard();
        if (!cb || text.isEmpty()) {
            return false;
        }
        cb->setText(text);
        return true;
    }
};
