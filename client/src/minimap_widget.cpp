#include "minimap_widget.h"

#include <QPainter>

namespace strategium::client {

MinimapWidget::MinimapWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(220, 220);
}

void MinimapWidget::setGameState(const GameStatePtr &state)
{
    m_state = state;
    update();
}

void MinimapWidget::setLocalPlayerId(int playerId)
{
    m_localPlayerId = playerId;
    update();
}

void MinimapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);
    painter.fillRect(rect(), QColor(20, 28, 34));

    if (!m_state || !m_state->hasMap()) {
        painter.setPen(Qt::white);
        painter.drawText(rect(), Qt::AlignCenter, QStringLiteral("Minimap"));
        return;
    }

    const double scaleX = static_cast<double>(width()) / m_state->mapWidth;
    const double scaleY = static_cast<double>(height()) / m_state->mapHeight;

    for (int y = 0; y < m_state->mapHeight; ++y) {
        for (int x = 0; x < m_state->mapWidth; ++x) {
            const CellState *cell = m_state->cellAt(x, y);
            if (!cell) {
                continue;
            }

            QColor color(70, 110, 70);
            switch (cell->type) {
            case CellType::Wall: color = QColor(120, 120, 120); break;
            case CellType::Stone: color = QColor(100, 100, 110); break;
            case CellType::Water: color = QColor(70, 120, 180); break;
            case CellType::Building: color = QColor(145, 120, 85); break;
            case CellType::Surface: break;
            }

            if (cell->hasResource) {
                if (cell->resourceType == ResourceType::Food) {
                    color = QColor(210, 155, 85);
                } else if (cell->resourceType == ResourceType::Stone) {
                    color = QColor(145, 145, 155);
                }
            }

            if (!cell->visible) {
                color = QColor(0, 0, 0, cell->explored ? 140 : 220);
            }

            painter.fillRect(QRectF(x * scaleX, y * scaleY, scaleX + 1.0, scaleY + 1.0), color);
        }
    }

    for (auto it = m_state->entities.constBegin(); it != m_state->entities.constEnd(); ++it) {
        const EntityState &entity = it.value();
        QColor color = entity.ownerId == m_localPlayerId ? QColor(250, 230, 90) : QColor(235, 90, 90);
        if (entity.ownerId == m_localPlayerId && m_state->players.contains(entity.ownerId)) {
            color = m_state->players[entity.ownerId].color.lighter(130);
        }
        const double width = entity.isBuilding() ? qMax(3.0, entity.width * scaleX) : qMax(2.0, scaleX);
        const double height = entity.isBuilding() ? qMax(3.0, entity.height * scaleY) : qMax(2.0, scaleY);
        painter.fillRect(QRectF(entity.x * scaleX, entity.y * scaleY, width, height), color);
    }
}

}  // namespace strategium::client
