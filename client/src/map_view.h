#pragma once

#include "client_state.h"

#include <QPoint>
#include <QWidget>

namespace strategium::client {

class MapView : public QWidget {
    Q_OBJECT

public:
    explicit MapView(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    void setGameState(const GameStatePtr &state);
    void setLocalPlayerId(int playerId);
    void setSelectedEntities(const QSet<quint64> &entityIds);
    int cellSize() const { return m_cellSize; }
    void setCellSize(int cellSize);
    void zoomIn();
    void zoomOut();
    void fitToViewSize(const QSize &viewportSize);
    void setTargetingMode(bool enabled);
    void setPlacementPreviewSize(int width, int height, bool validatePlacement = false);

signals:
    void selectionChanged(const QVector<quint64> &entityIds);
    void mapCellActivated(int x, int y, Qt::MouseButton button);
    void contextMenuRequested(int x, int y, const QPoint &globalPos);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    QRect cellRect(int x, int y) const;
    QPoint pointToCell(const QPoint &point) const;
    QRect normalizedSelectionRect() const;
    void emitSelectionForRect(const QRect &selectionRect);
    void paintGrid(QPainter &painter);
    void paintCells(QPainter &painter);
    void paintEntities(QPainter &painter);
    void paintSelection(QPainter &painter);
    void paintTargetingOverlay(QPainter &painter);
    QColor colorForCell(const CellState &cell) const;
    QColor colorForEntity(const EntityState &entity) const;

    GameStatePtr m_state;
    int m_localPlayerId = -1;
    QSet<quint64> m_selectedEntities;
    int m_cellSize = 28;
    int m_minCellSize = 12;
    int m_maxCellSize = 72;
    bool m_targetingMode = false;
    bool m_dragSelecting = false;
    QPoint m_hoverCell{-1, -1};
    int m_previewWidth = 1;
    int m_previewHeight = 1;
    bool m_validatePlacement = false;
    QPoint m_dragStart;
    QPoint m_dragCurrent;
};

}  // namespace strategium::client
