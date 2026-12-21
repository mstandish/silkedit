#include "rowmodel.h"

#include <algorithm>

using namespace Qt::StringLiterals;

QVariant RowModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const QVariantMap &row = m_rows[index.row()];
    switch (role) {
    case RowRole:
        return row;
    case SectionRole:
        return row.value(u"section"_s);
    }
    return {};
}

void RowModel::setRows(const QList<QVariantMap> &rows)
{
    const bool sameIds = std::ranges::equal(rows, m_rows, [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(u"id"_s) == b.value(u"id"_s) && a.value(u"section"_s) == b.value(u"section"_s);
    });
    if (!sameIds) {
        beginResetModel();
        m_rows = rows;
        endResetModel();
        Q_EMIT countChanged();
        return;
    }
    for (int i = 0; i < rows.size(); ++i) {
        if (rows[i] != m_rows[i]) {
            m_rows[i] = rows[i];
            Q_EMIT dataChanged(index(i), index(i));
        }
    }
}
