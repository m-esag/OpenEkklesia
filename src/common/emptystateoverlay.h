#ifndef OE_EMPTY_STATE_OVERLAY_H
#define OE_EMPTY_STATE_OVERLAY_H

#include <QAbstractItemView>
#include <QLabel>

// Overlay empty-state for item views: a themed "No X yet — <action>" label
// painted over a view's viewport whenever the view's model has no rows.
// Attach once in setupUI(); the overlay tracks model changes and resizes
// itself, so refresh functions need no per-view empty-check code.
//
// Pattern (from the UI review): an empty state must TEACH the next action —
// "No X yet — <do Y>" — never leave a blank void.
class EmptyStateOverlay : public QLabel {
public:
    // view: the widget whose emptiness drives visibility. The overlay becomes
    // a child of the view's viewport and follows its resizes.
    EmptyStateOverlay(QAbstractItemView* view, const QString& title,
                      const QString& hint = QString());

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refresh();
    void connectModel();
    QAbstractItemView* m_view;
    QAbstractItemModel* m_connectedModel = nullptr;
};

#endif // OE_EMPTY_STATE_OVERLAY_H
