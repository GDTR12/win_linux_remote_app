#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QVector>

class MessageCodec
{
public:
    static QByteArray encode(const QJsonObject &message);
    QVector<QJsonObject> append(const QByteArray &bytes);

private:
    QByteArray m_buffer;
};

