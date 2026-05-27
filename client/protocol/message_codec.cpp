#include "protocol/message_codec.h"

#include <QDataStream>
#include <QIODevice>
#include <QJsonDocument>

QByteArray MessageCodec::encode(const QJsonObject &message)
{
    const QByteArray payload = QJsonDocument(message).toJson(QJsonDocument::Compact);
    QByteArray packet;
    QDataStream stream(&packet, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << quint32(payload.size());
    packet.append(payload);
    return packet;
}

QVector<QJsonObject> MessageCodec::append(const QByteArray &bytes)
{
    m_buffer.append(bytes);
    QVector<QJsonObject> messages;
    while (m_buffer.size() >= int(sizeof(quint32))) {
        QDataStream stream(m_buffer.left(sizeof(quint32)));
        stream.setByteOrder(QDataStream::BigEndian);
        quint32 payloadSize = 0;
        stream >> payloadSize;
        if (m_buffer.size() < int(sizeof(quint32) + payloadSize)) {
            break;
        }
        const QByteArray payload = m_buffer.mid(sizeof(quint32), payloadSize);
        m_buffer.remove(0, sizeof(quint32) + payloadSize);
        const QJsonDocument document = QJsonDocument::fromJson(payload);
        if (document.isObject()) {
            messages.append(document.object());
        }
    }
    return messages;
}
