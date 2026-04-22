#pragma once

#include "client_types.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QRect>

namespace strategium::client {

class ClientGameState {
public:
    int tick = 0;
    int mapWidth = 0;
    int mapHeight = 0;
    QVector<CellState> cells;
    QHash<quint64, EntityState> entities;
    QHash<int, PlayerState> players;

    void clear();

    bool hasMap() const;
    int cellIndex(int x, int y) const;
    CellState *cellAt(int x, int y);
    const CellState *cellAt(int x, int y) const;
    QRect mapRect() const;

    QVector<quint64> entityIdsAt(int x, int y) const;
    QVector<quint64> ownedEntityIdsInRect(const QRect &rect, int playerId) const;

    void applyGameStateJson(const QJsonObject &object);
    void applyDeltaJson(const QJsonObject &object);

private:
    void resizeMap(int width, int height);
    void ensureMapContains(int x, int y);
    void applyPlayers(const QJsonArray &playersArray);
    void applyMap(const QJsonObject &mapObject);
    void applyEntities(const QJsonArray &entitiesArray);
    void applyEntityDelta(const QJsonObject &deltaObject);
    void applyPlayerDelta(const QJsonObject &deltaObject);
    void applyCellDelta(const QJsonObject &deltaObject);
};

using GameStatePtr = QSharedPointer<ClientGameState>;

}  // namespace strategium::client

Q_DECLARE_METATYPE(strategium::client::GameStatePtr)
