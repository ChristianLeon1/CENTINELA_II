// AÑO: 2026 CREADOR: Christian Yael Ramírez León
//
// Modelo del monitor serial: cada trama recibida tal como llegó.
//
// Es un modelo de lista acotado (2000 líneas). El ListView de QML solo crea
// delegados para las líneas visibles, así que un flujo alto de paquetes no
// cuesta más que unas pocas filas por cuadro. Mientras el panel no está
// visible las líneas se acumulan aparte y se insertan de golpe al mostrarse.

#pragma once

#include "telemetryhub.h"

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QtQml/qqmlregistration.h>

#include <deque>

class SerialLogModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Lo crea Backend")

    Q_PROPERTY(bool showTimestamp READ showTimestamp WRITE setShowTimestamp NOTIFY showTimestampChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QString info READ info NOTIFY infoChanged)

public:
    static constexpr std::size_t kMaxLineas = 2000;

    explicit SerialLogModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool showTimestamp() const { return m_showTimestamp; }
    void setShowTimestamp(bool v);
    bool paused() const { return m_paused; }
    void setPaused(bool v);
    bool active() const { return m_active; }
    void setActive(bool v);
    QString info() const { return m_info; }

    // Hilo GUI, una vez por cuadro
    void append(std::deque<RawLine>& lineas, qint64 recibidas);
    void tick();

    Q_INVOKABLE void clear();

Q_SIGNALS:
    void showTimestampChanged();
    void pausedChanged();
    void activeChanged();
    void infoChanged();
    void linesAppended();

private:
    void flushPending();

    std::deque<RawLine> m_rows;
    std::deque<RawLine> m_pending;
    bool m_showTimestamp = true;
    bool m_paused = false;
    bool m_active = false;
    qint64 m_total = 0;
    qint64 m_nTasa = 0;
    QElapsedTimer m_tTasa;
    QString m_info = QStringLiteral("0 líneas · 0.0 paq/s");
};
