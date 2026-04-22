#include "client_state.h"

#include <QJsonArray>

#include <algorithm>

namespace strategium::client {

namespace {

template <typename Enum>
Enum enumFromJson(const QJsonValue &value, Enum fallback)
{
    if (!value.isDouble()) {
        return fallback;
    }
    return static_cast<Enum>(value.toInt(static_cast<int>(fallback)));
}

QColor colorFromInt(int value)
{
    return QColor::fromRgb(value & 0x00FFFFFF);
}

}  // namespace

QString entityTypeName(EntityType type)
{
    switch (type) {
    case EntityType::Unit: return QStringLiteral("Unit");
    case EntityType::Building: return QStringLiteral("Building");
    case EntityType::None: return QStringLiteral("None");
    }
    return QStringLiteral("Unknown");
}

QString unitTypeName(UnitType type)
{
    switch (type) {
    case UnitType::Worker: return QStringLiteral("Worker");
    case UnitType::Warrior: return QStringLiteral("Warrior");
    case UnitType::None: return QStringLiteral("None");
    }
    return QStringLiteral("Unknown");
}

QString buildingTypeName(BuildingType type)
{
    switch (type) {
    case BuildingType::MainHall: return QStringLiteral("Main Hall");
    case BuildingType::Wall: return QStringLiteral("Wall");
    case BuildingType::Storage: return QStringLiteral("Storage");
    case BuildingType::Barracks: return QStringLiteral("Barracks");
    case BuildingType::None: return QStringLiteral("None");
    }
    return QStringLiteral("Unknown");
}

QString unitStateName(UnitState state)
{
    switch (state) {
    case UnitState::Idle: return QStringLiteral("Idle");
    case UnitState::Moving: return QStringLiteral("Moving");
    case UnitState::Working: return QStringLiteral("Working");
    case UnitState::Fighting: return QStringLiteral("Fighting");
    case UnitState::Dead: return QStringLiteral("Dead");
    }
    return QStringLiteral("Unknown");
}

QString playerStatusName(PlayerStatus status)
{
    switch (status) {
    case PlayerStatus::Active: return QStringLiteral("Active");
    case PlayerStatus::Defeated: return QStringLiteral("Defeated");
    case PlayerStatus::Disconnected: return QStringLiteral("Disconnected");
    }
    return QStringLiteral("Unknown");
}

void ClientGameState::clear()
{
    tick = 0;
    mapWidth = 0;
    mapHeight = 0;
    cells.clear();
    entities.clear();
    players.clear();
}

bool ClientGameState::hasMap() const
{
    return mapWidth > 0 && mapHeight > 0 && cells.size() == mapWidth * mapHeight;
}

int ClientGameState::cellIndex(int x, int y) const
{
    if (x < 0 || y < 0 || x >= mapWidth || y >= mapHeight) {
        return -1;
    }
    return y * mapWidth + x;
}

CellState *ClientGameState::cellAt(int x, int y)
{
    const int index = cellIndex(x, y);
    if (index < 0) {
        return nullptr;
    }
    return &cells[index];
}

const CellState *ClientGameState::cellAt(int x, int y) const
{
    const int index = cellIndex(x, y);
    if (index < 0) {
        return nullptr;
    }
    return &cells[index];
}

QRect ClientGameState::mapRect() const
{
    return QRect(0, 0, std::max(0, mapWidth), std::max(0, mapHeight));
}

QVector<quint64> ClientGameState::entityIdsAt(int x, int y) const
{
    QVector<quint64> result;
    for (auto it = entities.constBegin(); it != entities.constEnd(); ++it) {
        const EntityState &entity = it.value();
        if (entity.isBuilding()) {
            if (x >= entity.x && x < entity.x + entity.width &&
                y >= entity.y && y < entity.y + entity.height) {
                result.append(entity.id);
            }
        } else if (entity.x == x && entity.y == y) {
            result.append(entity.id);
        }
    }
    std::sort(result.begin(), result.end(), [this](quint64 left, quint64 right) {
        const EntityState a = entities.value(left);
        const EntityState b = entities.value(right);
        if (a.isUnit() != b.isUnit()) {
            return a.isUnit();
        }
        return a.id < b.id;
    });
    return result;
}

QVector<quint64> ClientGameState::ownedEntityIdsInRect(const QRect &rect, int playerId) const
{
    QVector<quint64> result;
    for (auto it = entities.constBegin(); it != entities.constEnd(); ++it) {
        const EntityState &entity = it.value();
        if (!entity.isOwnedBy(playerId) || !entity.isAlive()) {
            continue;
        }
        const QPoint point(entity.x, entity.y);
        if (rect.contains(point)) {
            result.append(entity.id);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

void ClientGameState::resizeMap(int width, int height)
{
    if (width <= 0 || height <= 0) {
        mapWidth = 0;
        mapHeight = 0;
        cells.clear();
        return;
    }

    QVector<CellState> resized(width * height);
    const int copyWidth = std::min(width, mapWidth);
    const int copyHeight = std::min(height, mapHeight);

    for (int y = 0; y < copyHeight; ++y) {
        for (int x = 0; x < copyWidth; ++x) {
            resized[y * width + x] = cells[y * mapWidth + x];
        }
    }

    mapWidth = width;
    mapHeight = height;
    cells = std::move(resized);
}

void ClientGameState::ensureMapContains(int x, int y)
{
    if (x < 0 || y < 0) {
        return;
    }
    int targetWidth = mapWidth;
    int targetHeight = mapHeight;
    if (x >= targetWidth) {
        targetWidth = x + 1;
    }
    if (y >= targetHeight) {
        targetHeight = y + 1;
    }
    if (targetWidth != mapWidth || targetHeight != mapHeight) {
        resizeMap(targetWidth, targetHeight);
    }
}

void ClientGameState::applyPlayers(const QJsonArray &playersArray)
{
    players.clear();
    for (const QJsonValue &playerValue : playersArray) {
        if (!playerValue.isObject()) {
            continue;
        }
        const QJsonObject playerObject = playerValue.toObject();
        PlayerState player;
        player.id = playerObject.value(QStringLiteral("id")).toInt(-1);
        player.name = playerObject.value(QStringLiteral("name")).toString();
        player.color = colorFromInt(playerObject.value(QStringLiteral("color")).toInt(0xFFFFFF));
        player.status = enumFromJson(playerObject.value(QStringLiteral("status")), PlayerStatus::Active);

        const QJsonObject resources = playerObject.value(QStringLiteral("resources")).toObject();
        player.food = resources.value(QStringLiteral("food")).toInt();
        player.stone = resources.value(QStringLiteral("stone")).toInt();
        players.insert(player.id, player);
    }
}

void ClientGameState::applyMap(const QJsonObject &mapObject)
{
    const int width = mapObject.value(QStringLiteral("width")).toInt();
    const int height = mapObject.value(QStringLiteral("height")).toInt();
    resizeMap(width, height);

    for (CellState &cell : cells) {
        cell = CellState{};
    }

    const QJsonArray cellsArray = mapObject.value(QStringLiteral("cells")).toArray();
    for (const QJsonValue &cellValue : cellsArray) {
        if (!cellValue.isObject()) {
            continue;
        }
        const QJsonObject cellObject = cellValue.toObject();
        const int x = cellObject.value(QStringLiteral("x")).toInt(-1);
        const int y = cellObject.value(QStringLiteral("y")).toInt(-1);
        CellState *cell = cellAt(x, y);
        if (!cell) {
            continue;
        }

        const bool hiddenOnly = cellObject.contains(QStringLiteral("visible")) &&
                                !cellObject.value(QStringLiteral("visible")).toBool(true) &&
                                !cellObject.contains(QStringLiteral("type"));

        if (hiddenOnly) {
            cell->visible = false;
            cell->explored = false;
            continue;
        }

        cell->type = enumFromJson(cellObject.value(QStringLiteral("type")), CellType::Surface);
        cell->passable = cellObject.value(QStringLiteral("passable")).toBool(true);
        cell->durability = cellObject.value(QStringLiteral("durability")).toInt(0);
        cell->visible = cellObject.value(QStringLiteral("visible")).toBool(true);
        cell->explored = cell->visible;
        cell->hasResource = false;
        cell->resourceType = ResourceType::None;
        cell->resourceAmount = 0;

        if (cellObject.contains(QStringLiteral("resource")) && cellObject.value(QStringLiteral("resource")).isObject()) {
            const QJsonObject resource = cellObject.value(QStringLiteral("resource")).toObject();
            cell->hasResource = true;
            cell->resourceType = enumFromJson(resource.value(QStringLiteral("type")), ResourceType::None);
            cell->resourceAmount = resource.value(QStringLiteral("amount")).toInt();
        }
    }
}

void ClientGameState::applyEntities(const QJsonArray &entitiesArray)
{
    entities.clear();
    for (const QJsonValue &entityValue : entitiesArray) {
        if (!entityValue.isObject()) {
            continue;
        }
        const QJsonObject entityObject = entityValue.toObject();
        EntityState entity;
        entity.id = entityObject.value(QStringLiteral("id")).toVariant().toULongLong();
        entity.type = enumFromJson(entityObject.value(QStringLiteral("type")), EntityType::None);
        entity.ownerId = entityObject.value(QStringLiteral("owner_id")).toInt(-1);
        entity.x = entityObject.value(QStringLiteral("x")).toInt();
        entity.y = entityObject.value(QStringLiteral("y")).toInt();
        entity.health = entityObject.value(QStringLiteral("health")).toInt();
        entity.maxHealth = entityObject.value(QStringLiteral("max_health")).toInt();
        entity.unitType = enumFromJson(entityObject.value(QStringLiteral("unit_type")), UnitType::None);
        entity.unitState = enumFromJson(entityObject.value(QStringLiteral("state")), UnitState::Idle);
        entity.speed = entityObject.value(QStringLiteral("speed")).toDouble(0.0);
        entity.currentCommandId = entityObject.value(QStringLiteral("current_command_id")).toInt(-1);
        entity.buildingType = enumFromJson(entityObject.value(QStringLiteral("building_type")), BuildingType::None);
        entity.width = entityObject.value(QStringLiteral("width")).toInt(1);
        entity.height = entityObject.value(QStringLiteral("height")).toInt(1);
        entity.complete = entityObject.value(QStringLiteral("complete")).toBool(true);
        entities.insert(entity.id, entity);

        if (players.contains(entity.ownerId)) {
            players[entity.ownerId].entityIds.insert(entity.id);
        }
    }
}

void ClientGameState::applyGameStateJson(const QJsonObject &object)
{
    clear();
    tick = object.value(QStringLiteral("tick")).toInt(0);
    applyPlayers(object.value(QStringLiteral("players")).toArray());
    applyMap(object.value(QStringLiteral("map")).toObject());
    applyEntities(object.value(QStringLiteral("entities")).toArray());
}

void ClientGameState::applyEntityDelta(const QJsonObject &deltaObject)
{
    const quint64 id = deltaObject.value(QStringLiteral("id")).toVariant().toULongLong();
    const EntityDeltaType deltaType = enumFromJson(deltaObject.value(QStringLiteral("delta_type")), EntityDeltaType::Modified);

    if (deltaType == EntityDeltaType::Removed) {
        const int ownerId = entities.contains(id) ? entities[id].ownerId : -1;
        entities.remove(id);
        if (players.contains(ownerId)) {
            players[ownerId].entityIds.remove(id);
        }
        return;
    }

    EntityState entity = entities.value(id);
    const int previousOwnerId = entity.ownerId;
    entity.id = id;
    entity.type = enumFromJson(deltaObject.value(QStringLiteral("entity_type")), entity.type);
    entity.ownerId = deltaObject.value(QStringLiteral("owner_id")).toInt(entity.ownerId);
    entity.x = deltaObject.value(QStringLiteral("x")).toInt(entity.x);
    entity.y = deltaObject.value(QStringLiteral("y")).toInt(entity.y);
    entity.health = deltaObject.value(QStringLiteral("health")).toInt(entity.health);
    entity.maxHealth = deltaObject.value(QStringLiteral("max_health")).toInt(entity.maxHealth);
    entity.unitType = enumFromJson(deltaObject.value(QStringLiteral("unit_type")), entity.unitType);
    entity.unitState = enumFromJson(deltaObject.value(QStringLiteral("unit_state")), entity.unitState);
    entity.speed = deltaObject.value(QStringLiteral("speed")).toDouble(entity.speed);
    entity.currentCommandId = deltaObject.value(QStringLiteral("current_command_id")).toInt(entity.currentCommandId);
    entity.buildingType = enumFromJson(deltaObject.value(QStringLiteral("building_type")), entity.buildingType);
    entity.width = deltaObject.value(QStringLiteral("width")).toInt(entity.width);
    entity.height = deltaObject.value(QStringLiteral("height")).toInt(entity.height);
    entity.complete = deltaObject.value(QStringLiteral("complete")).toBool(entity.complete);

    entities.insert(id, entity);
    if (players.contains(previousOwnerId) && previousOwnerId != entity.ownerId) {
        players[previousOwnerId].entityIds.remove(id);
    }
    if (players.contains(entity.ownerId)) {
        players[entity.ownerId].entityIds.insert(id);
    }
}

void ClientGameState::applyPlayerDelta(const QJsonObject &deltaObject)
{
    const int playerId = deltaObject.value(QStringLiteral("id")).toInt(-1);
    if (playerId < 0) {
        return;
    }

    PlayerState player = players.value(playerId);
    player.id = playerId;
    player.status = enumFromJson(deltaObject.value(QStringLiteral("status")), player.status);

    if (deltaObject.value(QStringLiteral("resources_changed")).toBool(false)) {
        player.food = deltaObject.value(QStringLiteral("food")).toInt(player.food);
        player.stone = deltaObject.value(QStringLiteral("stone")).toInt(player.stone);
    }

    const QJsonArray addedIds = deltaObject.value(QStringLiteral("added_entity_ids")).toArray();
    for (const QJsonValue &value : addedIds) {
        player.entityIds.insert(value.toVariant().toULongLong());
    }

    const QJsonArray removedIds = deltaObject.value(QStringLiteral("removed_entity_ids")).toArray();
    for (const QJsonValue &value : removedIds) {
        player.entityIds.remove(value.toVariant().toULongLong());
    }

    players.insert(playerId, player);
}

void ClientGameState::applyCellDelta(const QJsonObject &deltaObject)
{
    const int x = deltaObject.value(QStringLiteral("x")).toInt(-1);
    const int y = deltaObject.value(QStringLiteral("y")).toInt(-1);
    if (x < 0 || y < 0) {
        return;
    }

    ensureMapContains(x, y);
    CellState *cell = cellAt(x, y);
    if (!cell) {
        return;
    }

    cell->type = enumFromJson(deltaObject.value(QStringLiteral("type")), cell->type);
    cell->passable = deltaObject.value(QStringLiteral("passable")).toBool(cell->passable);
    cell->durability = deltaObject.value(QStringLiteral("durability")).toInt(cell->durability);
    cell->visible = deltaObject.value(QStringLiteral("visible")).toBool(true);
    cell->explored = cell->visible || cell->explored;
    cell->hasResource = deltaObject.value(QStringLiteral("has_resource")).toBool(false);
    if (cell->hasResource) {
        cell->resourceType = enumFromJson(deltaObject.value(QStringLiteral("resource_type")), ResourceType::None);
        cell->resourceAmount = deltaObject.value(QStringLiteral("resource_amount")).toInt(0);
    } else {
        cell->resourceType = ResourceType::None;
        cell->resourceAmount = 0;
    }
}

void ClientGameState::applyDeltaJson(const QJsonObject &object)
{
    if (object.value(QStringLiteral("is_full_snapshot")).toBool(false)) {
        clear();
    }

    tick = object.value(QStringLiteral("tick")).toInt(tick);

    const QJsonArray entityDeltas = object.value(QStringLiteral("entity_deltas")).toArray();
    for (const QJsonValue &value : entityDeltas) {
        if (value.isObject()) {
            applyEntityDelta(value.toObject());
        }
    }

    const QJsonArray playerDeltas = object.value(QStringLiteral("player_deltas")).toArray();
    for (const QJsonValue &value : playerDeltas) {
        if (value.isObject()) {
            applyPlayerDelta(value.toObject());
        }
    }

    const QJsonArray cellDeltas = object.value(QStringLiteral("cell_deltas")).toArray();
    for (const QJsonValue &value : cellDeltas) {
        if (value.isObject()) {
            applyCellDelta(value.toObject());
        }
    }

    const QJsonArray fogDeltas = object.value(QStringLiteral("fog_deltas")).toArray();
    for (const QJsonValue &value : fogDeltas) {
        if (!value.isObject()) {
            continue;
        }
        const QJsonObject fogObject = value.toObject();
        const int x = fogObject.value(QStringLiteral("x")).toInt(-1);
        const int y = fogObject.value(QStringLiteral("y")).toInt(-1);
        ensureMapContains(x, y);
        CellState *cell = cellAt(x, y);
        if (!cell) {
            continue;
        }
        const FogVisibility visibility = enumFromJson(fogObject.value(QStringLiteral("visibility")), FogVisibility::Hidden);
        cell->visible = visibility == FogVisibility::Visible;
        cell->explored = visibility == FogVisibility::Visible || visibility == FogVisibility::Explored;
    }
}

}  // namespace strategium::client
