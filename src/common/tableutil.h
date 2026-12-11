#ifndef TABLEUTIL_H
#define TABLEUTIL_H

#include <QTableView>
#include "appsettings.h"
#include <QHeaderView>
#include <QSettings>
#include <QSqlQueryModel>
#include <QVariant>

namespace TableUtil {

// Settings key for the user preference (Settings > Interface):
//   true  (default) = columns stretch to fill the table width
//   false           = columns size to their contents (interactive)
inline bool autoColumnSizeEnabled() {
    return AppSettings().value("ui/autoColumnSize", true).toBool();
}

// Apply the app-wide table conventions to a view:
//   - consistent column sizing honoring the user's auto-size preference
//   - column sorting (works out of the box for QSqlTableModel-backed views;
//     for setQuery/QSqlQueryModel-backed tables wrap them in a proxy first,
//     then call applyStandardTableSetup)
// Call once, after setModel(). Safe to call again on model reset.
inline void applyStandardTableSetup(QTableView* view, bool interactiveSorting = true) {
    if (!view) return;

    QHeaderView* hdr = view->horizontalHeader();
    if (autoColumnSizeEnabled()) {
        hdr->setSectionResizeMode(QHeaderView::Stretch);
    } else {
        hdr->setSectionResizeMode(QHeaderView::Interactive);
        hdr->setSectionResizeMode(0, QHeaderView::ResizeToContents); // id/date columns stay compact
    }
    hdr->setStretchLastSection(true);

    if (interactiveSorting) {
        view->setSortingEnabled(true);
        // Sort by the first visible column initially, ascending.
        if (view->model() && view->model()->columnCount() > 0) {
            hdr->setSortIndicator(0, Qt::AscendingOrder);
        }
    }
    view->setAlternatingRowColors(true);
}

// A query model that right-aligns the currency columns of a table.
//
// A currency column is usually produced as a formatted string (SQLite's
// printf(), a "€12.34" literal), so the driver reports it as ordinary
// text and the view paints it left-aligned like prose. Left-aligned figures
// do not line up, so the eye cannot compare them down the column.
//
// This model answers Qt::TextAlignmentRole for those columns with
// Qt::AlignRight | Qt::AlignVCenter, which is what the view's delegate
// uses to lay the cell out. The header label itself is left untouched —
// only the numbers move.
//
// Columns are identified by their header text (the SQL alias), so the
// alignment follows the query instead of a hard-coded column index.
//
// No Q_OBJECT: the class adds no signals or slots, and a query model is
// only ever used through its own base-pointer API here.
class CurrencyAlignedQueryModel : public QSqlQueryModel {
public:
    explicit CurrencyAlignedQueryModel(QObject* parent = nullptr)
        : QSqlQueryModel(parent) {}

    // Header labels of the columns to right-align, e.g. {"Amount"}.
    void setCurrencyHeaders(const QStringList& headers) {
        m_currencyHeaders = headers;
    }

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override {
        if (role == Qt::TextAlignmentRole && isCurrencyColumn(index.column()))
            return QVariant(static_cast<int>(Qt::AlignRight | Qt::AlignVCenter));
        return QSqlQueryModel::data(index, role);
    }

    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override {
        if (role == Qt::TextAlignmentRole && orientation == Qt::Horizontal
            && isCurrencyColumn(section)) {
            return QVariant(static_cast<int>(Qt::AlignRight | Qt::AlignVCenter));
        }
        return QSqlQueryModel::headerData(section, orientation, role);
    }

private:
    bool isCurrencyColumn(int column) const {
        if (column < 0 || m_currencyHeaders.isEmpty()) return false;
        const QString label =
            headerData(column, Qt::Horizontal, Qt::DisplayRole).toString().trimmed();
        return m_currencyHeaders.contains(label, Qt::CaseInsensitive);
    }

    QStringList m_currencyHeaders;
};

} // namespace TableUtil

#endif // TABLEUTIL_H
