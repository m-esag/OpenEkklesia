#include "emptystateoverlay.h"

#include <QEvent>
#include <QResizeEvent>
#include "../ui/core/thememanager.h"

EmptyStateOverlay::EmptyStateOverlay(QAbstractItemView* view,
                                     const QString& title, const QString& hint)
    : QLabel(view->viewport()), m_view(view)
{
    const ThemeTokens tok = ThemeManager::instance().currentTokens();
    QString text = QString("<div style='font-size: 15px; font-weight: bold; color: %1;'>%2</div>")
                       .arg(tok.textSecondary.name(), title.toHtmlEscaped());
    if (!hint.isEmpty())
        text += QString("<div style='font-size: 12px; color: %1; margin-top: 6px;'>%2</div>")
                    .arg(tok.textMuted.name(), hint.toHtmlEscaped());
    setText(text);
    setAlignment(Qt::AlignCenter);
    setWordWrap(true);
    setStyleSheet("background-color: transparent; padding: 24px;");
    setAttribute(Qt::WA_TransparentForMouseEvents); // clicks reach the view beneath

    view->viewport()->installEventFilter(this);
    connectModel(); // many views get their model AFTER setupUI - see refresh()
    refresh();
}

bool EmptyStateOverlay::eventFilter(QObject* watched, QEvent* event) {
    if (watched == m_view->viewport()) {
        if (event->type() == QEvent::Resize || event->type() == QEvent::Show
            || event->type() == QEvent::ShowToParent) {
            setGeometry(static_cast<QWidget*>(watched)->rect());
            refresh();
        }
    }
    return QLabel::eventFilter(watched, event);
}

void EmptyStateOverlay::refresh() {
    QAbstractItemModel* model = m_view ? m_view->model() : nullptr;
    // Lazy connect: some views assign their model after setupUI completes.
    if (model && model != m_connectedModel) {
        connect(model, &QAbstractItemModel::rowsInserted, this, &EmptyStateOverlay::refresh);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &EmptyStateOverlay::refresh);
        connect(model, &QAbstractItemModel::modelReset, this, &EmptyStateOverlay::refresh);
        connect(model, &QAbstractItemModel::layoutChanged, this, &EmptyStateOverlay::refresh);
        m_connectedModel = model;
    }
    const int rows = model ? model->rowCount(m_view->rootIndex()) : 0;
    setVisible(rows == 0);
    if (isVisible() && parentWidget())
        setGeometry(parentWidget()->rect());
    raise();
}

void EmptyStateOverlay::connectModel() {
    if (m_view && m_view->model())
        refresh();
}
