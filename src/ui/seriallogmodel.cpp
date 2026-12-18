// AÑO: 2026 CREADOR: Christian Yael Ramírez León

#include "seriallogmodel.h"

#include <QDateTime>

SerialLogModel::SerialLogModel(QObject* parent)
    : QAbstractListModel(parent)
{
    m_tTasa.start();
}

int SerialLogModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant SerialLogModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= int(m_rows.size()) || role != Qt::DisplayRole)
        return {};
    const RawLine& l = m_rows[std::size_t(index.row())];
    if (!m_showTimestamp)
        return l.text;
    const QString hora = QDateTime::fromMSecsSinceEpoch(l.msecs).toString(QStringLiteral("HH:mm:ss.zzz"));
    return hora + QStringLiteral("  ") + l.text;
}

QHash<int, QByteArray> SerialLogModel::roleNames() const
{
    return {{Qt::DisplayRole, "display"}};
}

void SerialLogModel::setShowTimestamp(bool v)
{
    if (v == m_showTimestamp)
        return;
    m_showTimestamp = v;
    if (!m_rows.empty())
        Q_EMIT dataChanged(index(0), index(int(m_rows.size()) - 1), {Qt::DisplayRole});
    Q_EMIT showTimestampChanged();
}

void SerialLogModel::setPaused(bool v)
{
    if (v == m_paused)
        return;
    m_paused = v;
    Q_EMIT pausedChanged();
}

void SerialLogModel::setActive(bool v)
{
    if (v == m_active)
        return;
    m_active = v;
    if (m_active)
        flushPending();
    Q_EMIT activeChanged();
}

void SerialLogModel::append(std::deque<RawLine>& lineas, qint64 recibidas)
{
    m_total += recibidas;
    m_nTasa += recibidas;
    if (m_paused || lineas.empty())
        return;

    for (RawLine& l : lineas) {
        m_pending.push_back(std::move(l));
        if (m_pending.size() > kMaxLineas)
            m_pending.pop_front();
    }
    if (m_active)
        flushPending();
}

void SerialLogModel::flushPending()
{
    if (m_pending.empty())
        return;

    const std::size_t k = m_pending.size();
    if (k >= kMaxLineas || m_rows.empty()) {
        // Reemplazo total: más barato que insertar y recortar
        beginResetModel();
        m_rows.clear();
        while (m_pending.size() > kMaxLineas)
            m_pending.pop_front();
        std::swap(m_rows, m_pending);
        endResetModel();
    } else {
        const int n = int(m_rows.size());
        beginInsertRows(QModelIndex(), n, n + int(k) - 1);
        for (RawLine& l : m_pending)
            m_rows.push_back(std::move(l));
        m_pending.clear();
        endInsertRows();

        if (m_rows.size() > kMaxLineas) {
            const int sobra = int(m_rows.size() - kMaxLineas);
            beginRemoveRows(QModelIndex(), 0, sobra - 1);
            m_rows.erase(m_rows.begin(), m_rows.begin() + sobra);
            endRemoveRows();
        }
    }
    Q_EMIT linesAppended();
}

void SerialLogModel::tick()
{
    const qint64 ms = m_tTasa.elapsed();
    if (ms < 1000)
        return;
    const double tasa = double(m_nTasa) * 1000.0 / double(ms);
    m_info = QStringLiteral("%1 líneas · %2 paq/s").arg(m_total).arg(tasa, 0, 'f', 1);
    m_tTasa.restart();
    m_nTasa = 0;
    Q_EMIT infoChanged();
}

void SerialLogModel::clear()
{
    beginResetModel();
    m_rows.clear();
    m_pending.clear();
    endResetModel();
    m_total = 0;
    m_info = QStringLiteral("0 líneas · 0.0 paq/s");
    Q_EMIT infoChanged();
}
