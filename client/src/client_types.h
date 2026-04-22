#pragma once

#include <QColor>
#include <QHash>
#include <QMetaType>
#include <QSet>
#include <QSharedPointer>
#include <QString>
#include <QVector>

namespace strategium::client {

enum class EntityType {
    None = 0,
    Unit = 1,
    Building = 2
};

enum class UnitType {
    None = 0,
    Worker = 1,
    Warrior = 2
};

enum class BuildingType {
    None = 0,
    MainHall = 1,
    Wall = 2,
    Storage = 3,
    Barracks = 4
};

enum class CellType {
    Surface = 0,
    Wall = 1,
    Stone = 2,
    Water = 3,
    Building = 4
};

enum class PlayerStatus {
    Active = 0,
    Defeated = 1,
    Disconnected = 2
};

enum class UnitState {
    Idle = 0,
    Moving = 1,
    Working = 2,
    Fighting = 3,
    Dead = 4
};

enum class FogVisibility {
    Hidden = 0,
    Explored = 1,
    Visible = 2
};

enum class ResourceType {
    None = 0,
    Food = 1,
    Stone = 2
};

enum class EntityDeltaType {
    Added = 0,
    Modified = 1,
    Removed = 2
};

enum class PendingAction {
    None,
    Move,
    Attack,
    Gather,
    Dig,
    BuildMainHall,
    BuildWall,
    BuildStorage,
    BuildBarracks
};

struct CellState {
    CellType type = CellType::Surface;
    bool passable = true;
    int durability = 0;
    bool visible = false;
    bool explored = false;
    bool hasResource = false;
    ResourceType resourceType = ResourceType::None;
    int resourceAmount = 0;
};

struct EntityState {
    quint64 id = 0;
    EntityType type = EntityType::None;
    int ownerId = -1;
    int x = 0;
    int y = 0;
    int health = 0;
    int maxHealth = 0;

    UnitType unitType = UnitType::None;
    UnitState unitState = UnitState::Idle;
    double speed = 0.0;
    int currentCommandId = -1;

    BuildingType buildingType = BuildingType::None;
    int width = 1;
    int height = 1;
    bool complete = true;

    bool isOwnedBy(int playerId) const { return ownerId == playerId; }
    bool isAlive() const { return health > 0; }
    bool isUnit() const { return type == EntityType::Unit; }
    bool isBuilding() const { return type == EntityType::Building; }
};

struct PlayerState {
    int id = -1;
    QString name;
    QColor color = Qt::white;
    PlayerStatus status = PlayerStatus::Active;
    int food = 0;
    int stone = 0;
    QSet<quint64> entityIds;
};

QString entityTypeName(EntityType type);
QString unitTypeName(UnitType type);
QString buildingTypeName(BuildingType type);
QString unitStateName(UnitState state);
QString playerStatusName(PlayerStatus status);

}  // namespace strategium::client

Q_DECLARE_METATYPE(strategium::client::PendingAction)
