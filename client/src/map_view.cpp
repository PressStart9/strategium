#include "map_view.h"

#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

namespace strategium::client {

MapView::MapView(QWidget *parent)
    : QWidget(parent)
{
    setMouseTracking(true);
    setMinimumSize(1, 1);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Ignored);
    setContextMenuPolicy(Qt::DefaultContextMenu);
}

QSize MapView::sizeHint() const
{
    if (!m_state || !m_state->hasMap()) {
        return QSize(960, 720);
    }
    return QSize(m_state->mapWidth * m_cellSize, m_state->mapHeight * m_cellSize);
}

void MapView::setGameState(const GameStatePtr &state)
{
    m_state = state;
    updateGeometry();
    resize(sizeHint());
    update();
}

void MapView::setLocalPlayerId(int playerId)
{
    m_localPlayerId = playerId;
    update();
}

void MapView::setSelectedEntities(const QSet<quint64> &entityIds)
{
    m_selectedEntities = entityIds;
    update();
}

void MapView::setCellSize(int cellSize)
{
    const int clamped = qBound(m_minCellSize, cellSize, m_maxCellSize);
    if (clamped == m_cellSize) {
        return;
    }
    m_cellSize = clamped;
    updateGeometry();
    resize(sizeHint());
    update();
}

void MapView::zoomIn()
{
    setCellSize(m_cellSize + 4);
}

void MapView::zoomOut()
{
    setCellSize(m_cellSize - 4);
}

void MapView::fitToViewSize(const QSize &viewportSize)
{
    if (!m_state || !m_state->hasMap() || viewportSize.width() <= 0 || viewportSize.height() <= 0) {
        return;
    }

    const int widthCell = qMax(1, viewportSize.width() / qMax(1, m_state->mapWidth));
    const int heightCell = qMax(1, viewportSize.height() / qMax(1, m_state->mapHeight));
    setCellSize(qMin(widthCell, heightCell));
}

void MapView::setTargetingMode(bool enabled)
{
    m_targetingMode = enabled;
    if (enabled) {
        setCursor(Qt::CrossCursor);
    } else {
        unsetCursor();
        m_hoverCell = QPoint(-1, -1);
    }
    update();
}

void MapView::setPlacementPreviewSize(int width, int height, bool validatePlacement)
{
    m_previewWidth = qMax(1, width);
    m_previewHeight = qMax(1, height);
    m_validatePlacement = validatePlacement;
    update();
}

QRect MapView::cellRect(int x, int y) const
{
    return QRect(x * m_cellSize, y * m_cellSize, m_cellSize, m_cellSize);
}

QPoint MapView::pointToCell(const QPoint &point) const
{
    return QPoint(point.x() / m_cellSize, point.y() / m_cellSize);
}

QRect MapView::normalizedSelectionRect() const
{
    const QPoint startCell = pointToCell(m_dragStart);
    const QPoint currentCell = pointToCell(m_dragCurrent);
    QRect rect(startCell, currentCell);
    rect = rect.normalized();
    rect.setRight(rect.right() + 1);
    rect.setBottom(rect.bottom() + 1);
    return rect;
}

void MapView::emitSelectionForRect(const QRect &selectionRect)
{
    if (!m_state) {
        emit selectionChanged(QVector<quint64>{});
        return;
    }
    emit selectionChanged(m_state->ownedEntityIdsInRect(selectionRect, m_localPlayerId));
}

QColor MapView::colorForCell(const CellState &cell) const
{
    switch (cell.type) {
    case CellType::Surface: return QColor(110, 160, 110);
    case CellType::Wall: return QColor(120, 120, 120);
    case CellType::Stone: return QColor(100, 100, 110);
    case CellType::Water: return QColor(70, 120, 180);
    case CellType::Building: return QColor(145, 120, 85);
    }
    return QColor(80, 80, 80);
}

QColor MapView::colorForEntity(const EntityState &entity) const
{
    if (!m_state || !m_state->players.contains(entity.ownerId)) {
        return QColor(240, 240, 240);
    }

    if (entity.ownerId == m_localPlayerId) {
        return QColor(150, 245, 90);
    }
    return QColor(155, 75, 75);
}

void MapView::paintGrid(QPainter &painter)
{
    if (!m_state || !m_state->hasMap()) {
        return;
    }

    painter.setPen(QPen(QColor(0, 0, 0, 40), 1));
    for (int x = 0; x <= m_state->mapWidth; ++x) {
        painter.drawLine(x * m_cellSize, 0, x * m_cellSize, m_state->mapHeight * m_cellSize);
    }
    for (int y = 0; y <= m_state->mapHeight; ++y) {
        painter.drawLine(0, y * m_cellSize, m_state->mapWidth * m_cellSize, y * m_cellSize);
    }
}

void MapView::paintCells(QPainter &painter)
{
    if (!m_state || !m_state->hasMap()) {
        painter.fillRect(rect(), QColor(26, 34, 41));
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Waiting for map data..."));
        return;
    }

    for (int y = 0; y < m_state->mapHeight; ++y) {
        for (int x = 0; x < m_state->mapWidth; ++x) {
            const CellState *cell = m_state->cellAt(x, y);
            if (!cell) {
                continue;
            }

            QRect target = cellRect(x, y);
            painter.fillRect(target, colorForCell(*cell));

            if (cell->hasResource && cell->resourceType == ResourceType::Stone) {
                painter.setBrush(QColor(210, 210, 220));
                painter.setPen(Qt::NoPen);
                painter.drawEllipse(target.adjusted(8, 8, -8, -8));
            } else if (cell->hasResource && cell->resourceType == ResourceType::Food) {
                painter.setBrush(QColor(255, 180, 90));
                painter.setPen(Qt::NoPen);
                painter.drawRoundedRect(target.adjusted(9, 9, -9, -9), 4, 4);
            }

            if (!cell->visible) {
                painter.fillRect(target, QColor(0, 0, 0, cell->explored ? 140 : 210));
            }
        }
    }
}

void MapView::paintEntities(QPainter &painter)
{
    if (!m_state) {
        return;
    }

    for (auto it = m_state->entities.constBegin(); it != m_state->entities.constEnd(); ++it) {
        const EntityState &entity = it.value();
        QRect drawRect;

        if (entity.isBuilding()) {
            drawRect = QRect(entity.x * m_cellSize,
                             entity.y * m_cellSize,
                             entity.width * m_cellSize,
                             entity.height * m_cellSize);
        } else {
            drawRect = cellRect(entity.x, entity.y).adjusted(5, 5, -5, -5);
        }

        painter.setPen(Qt::NoPen);
        QColor entityColor = colorForEntity(entity);
        QColor outlineColor = entity.ownerId == m_localPlayerId
                                  ? QColor(210, 255, 120)
                                  : QColor(255, 110, 110);
        if (entity.isBuilding()) {
            switch (entity.buildingType) {
            case BuildingType::MainHall: entityColor = entityColor.lighter(110); break;
            case BuildingType::Wall: entityColor = QColor(130, 130, 130); break;
            case BuildingType::Storage: entityColor = QColor(180, 145, 90); break;
            case BuildingType::Barracks: entityColor = QColor(170, 95, 95); break;
            case BuildingType::None: break;
            }
        }
        painter.setBrush(entityColor);
        if (entity.isBuilding()) {
            painter.setPen(QPen(outlineColor, 2));
            painter.drawRect(drawRect.adjusted(3, 3, -3, -3));

            const QRect accentRect(drawRect.left() + 4, drawRect.top() + 4,
                                   qMax(6, drawRect.width() / 5), drawRect.height() - 8);
            painter.fillRect(accentRect, outlineColor);
        } else if (entity.unitType == UnitType::Worker) {
            painter.setPen(QPen(outlineColor, 2));
            painter.drawEllipse(drawRect);
        } else {
            painter.setPen(QPen(outlineColor, 2));
            QPolygon polygon;
            polygon << QPoint(drawRect.center().x(), drawRect.top())
                    << QPoint(drawRect.right(), drawRect.bottom())
                    << QPoint(drawRect.left(), drawRect.bottom());
            painter.drawPolygon(polygon);
        }

        painter.setPen(entity.ownerId == m_localPlayerId ? QColor(24, 50, 18) : Qt::white);
        QFont font = painter.font();
        font.setBold(true);
        font.setPointSize(qMax(7, m_cellSize / 3));
        painter.setFont(font);
        QString marker;
        if (entity.isUnit()) {
            marker = entity.unitType == UnitType::Worker ? QStringLiteral("W") : QStringLiteral("R");
        } else {
            switch (entity.buildingType) {
            case BuildingType::MainHall: marker = QStringLiteral("H"); break;
            case BuildingType::Wall: marker = QStringLiteral("#"); break;
            case BuildingType::Storage: marker = QStringLiteral("S"); break;
            case BuildingType::Barracks: marker = QStringLiteral("B"); break;
            case BuildingType::None: marker = QStringLiteral("?"); break;
            }
        }
        const QRect labelRect = drawRect.adjusted(entity.isBuilding() ? qMax(6, drawRect.width() / 6) : 0, 0, 0, 0);
        painter.drawText(labelRect, Qt::AlignCenter, marker);

        if (entity.maxHealth > 0) {
            const int barWidth = qMax(14, drawRect.width() * 2 / 3);
            const int barLeft = drawRect.center().x() - barWidth / 2;
            const QRect barRect(barLeft, drawRect.top() - 7, barWidth, 4);
            painter.fillRect(barRect, QColor(40, 40, 40, 180));
            const int width = static_cast<int>((barRect.width() * entity.health) / qMax(1, entity.maxHealth));
            painter.fillRect(QRect(barRect.left(), barRect.top(), width, barRect.height()), QColor(70, 210, 90));
        }
    }
}

void MapView::paintSelection(QPainter &painter)
{
    if (!m_state) {
        return;
    }

    painter.setBrush(Qt::NoBrush);
    for (quint64 id : m_selectedEntities) {
        if (!m_state->entities.contains(id)) {
            continue;
        }
        const EntityState &entity = m_state->entities[id];
        QRect selectionRect;
        if (entity.isBuilding()) {
            selectionRect = QRect(entity.x * m_cellSize,
                                  entity.y * m_cellSize,
                                  entity.width * m_cellSize,
                                  entity.height * m_cellSize);
        } else {
            selectionRect = cellRect(entity.x, entity.y).adjusted(2, 2, -2, -2);
        }

        painter.setPen(QPen(QColor(255, 230, 70), 2));
        painter.drawRect(selectionRect);
    }

    if (m_dragSelecting) {
        painter.setPen(QPen(QColor(255, 255, 255, 180), 1, Qt::DashLine));
        painter.setBrush(QColor(255, 255, 255, 35));
        painter.drawRect(QRect(m_dragStart, m_dragCurrent).normalized());
    }
}

void MapView::paintTargetingOverlay(QPainter &painter)
{
    if (!m_targetingMode || !m_state || !m_state->hasMap()) {
        return;
    }

    painter.fillRect(rect(), QColor(30, 80, 30, 35));

    if (m_hoverCell.x() < 0 || m_hoverCell.y() < 0) {
        return;
    }

    QRect hoverRect(m_hoverCell.x() * m_cellSize,
                    m_hoverCell.y() * m_cellSize,
                    m_previewWidth * m_cellSize,
                    m_previewHeight * m_cellSize);

    bool validPlacement = true;
    if (m_validatePlacement && m_state && m_previewWidth > 0 && m_previewHeight > 0) {
        for (int dy = 0; dy < m_previewHeight; ++dy) {
            for (int dx = 0; dx < m_previewWidth; ++dx) {
                const int x = m_hoverCell.x() + dx;
                const int y = m_hoverCell.y() + dy;
                const CellState *cell = m_state->cellAt(x, y);
                if (!cell || !cell->passable || !m_state->entityIdsAt(x, y).isEmpty()) {
                    validPlacement = false;
                    break;
                }
            }
            if (!validPlacement) {
                break;
            }
        }
    }

    const QColor frameColor = validPlacement ? QColor(255, 210, 80) : QColor(230, 90, 90);
    const QColor fillColor = validPlacement ? QColor(255, 210, 80, 45) : QColor(230, 90, 90, 55);
    painter.setPen(QPen(frameColor, 2));
    painter.setBrush(fillColor);
    painter.drawRect(hoverRect.adjusted(1, 1, -1, -1));

    painter.setPen(QPen(QColor(255, 255, 255, 180), 1));
    painter.drawLine(hoverRect.center().x(), hoverRect.top(), hoverRect.center().x(), hoverRect.bottom());
    painter.drawLine(hoverRect.left(), hoverRect.center().y(), hoverRect.right(), hoverRect.center().y());
}

void MapView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    paintCells(painter);
    paintGrid(painter);
    paintEntities(painter);
    paintSelection(painter);
    paintTargetingOverlay(painter);
}

void MapView::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragSelecting = true;
        m_dragStart = event->pos();
        m_dragCurrent = event->pos();
        update();
        return;
    }

    if (event->button() == Qt::RightButton) {
        const QPoint cell = pointToCell(event->pos());
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        emit contextMenuRequested(cell.x(), cell.y(), event->globalPosition().toPoint());
#else
        emit contextMenuRequested(cell.x(), cell.y(), event->globalPos());
#endif
        return;
    }

    QWidget::mousePressEvent(event);
}

void MapView::mouseMoveEvent(QMouseEvent *event)
{
    if (m_targetingMode) {
        m_hoverCell = pointToCell(event->pos());
        update();
    }

    if (m_dragSelecting) {
        m_dragCurrent = event->pos();
        update();
        return;
    }

    QWidget::mouseMoveEvent(event);
}

void MapView::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton || !m_dragSelecting) {
        QWidget::mouseReleaseEvent(event);
        return;
    }

    m_dragCurrent = event->pos();
    const QRect pixelRect = QRect(m_dragStart, m_dragCurrent).normalized();
    const bool clickSelection = pixelRect.width() < 6 && pixelRect.height() < 6;
    const QPoint cell = pointToCell(event->pos());

    if (m_targetingMode) {
        m_dragSelecting = false;
        emit mapCellActivated(cell.x(), cell.y(), Qt::LeftButton);
        update();
        return;
    }

    if (clickSelection) {
        if (!m_state) {
            emit selectionChanged(QVector<quint64>{});
        } else {
            QVector<quint64> candidates = m_state->entityIdsAt(cell.x(), cell.y());
            QVector<quint64> owned;
            for (quint64 id : candidates) {
                if (m_state->entities.contains(id) && m_state->entities[id].ownerId == m_localPlayerId) {
                    owned.append(id);
                }
            }
            if (!owned.isEmpty()) {
                emit selectionChanged(QVector<quint64>{owned.first()});
            } else {
                emit selectionChanged(QVector<quint64>{});
            }
        }
        emit mapCellActivated(cell.x(), cell.y(), Qt::LeftButton);
    } else {
        emitSelectionForRect(normalizedSelectionRect());
    }

    m_dragSelecting = false;
    update();
}

void MapView::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers().testFlag(Qt::ControlModifier)) {
        if (event->angleDelta().y() > 0) {
            zoomIn();
        } else if (event->angleDelta().y() < 0) {
            zoomOut();
        }
        event->accept();
        return;
    }

    QWidget::wheelEvent(event);
}

}  // namespace strategium::client
