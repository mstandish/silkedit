#pragma once

#include <QAbstractListModel>
#include <QVariantMap>

// A list of rows, each a QVariantMap with an "id". Setting rows with the same ids only reports the rows that changed,
// so a view keeps its scroll position and focus when the save is edited.
class RowModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles { RowRole = Qt::UserRole + 1, SectionRole };

    using QAbstractListModel::QAbstractListModel;

    int count() const { return m_rows.size(); }
    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override { return {{RowRole, "row"}, {SectionRole, "section"}}; }

    void setRows(const QList<QVariantMap> &rows);

Q_SIGNALS:
    void countChanged();

private:
    QList<QVariantMap> m_rows;
};
