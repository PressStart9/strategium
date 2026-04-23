#include "client_state.h"
#include "map_view.h"
#include "network_client.h"
#include "state_processor.h"

#include <QApplication>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

using namespace strategium::client;

namespace {

QByteArray compact(const QJsonObject &object)
{
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

QJsonObject playerJson(int id, const QString &name, int color, int food, int stone)
{
    QJsonObject resources;
    resources.insert(QStringLiteral("food"), food);
    resources.insert(QStringLiteral("stone"), stone);

    QJsonObject player;
    player.insert(QStringLiteral("id"), id);
    player.insert(QStringLiteral("name"), name);
    player.insert(QStringLiteral("color"), color);
    player.insert(QStringLiteral("status"), 0);
    player.insert(QStringLiteral("resources"), resources);
    return player;
}

QJsonObject cellJson(int x, int y, int type, bool passable)
{
    QJsonObject cell;
    cell.insert(QStringLiteral("x"), x);
    cell.insert(QStringLiteral("y"), y);
    cell.insert(QStringLiteral("type"), type);
    cell.insert(QStringLiteral("passable"), passable);
    return cell;
}

QJsonObject unitJson(quint64 id, int owner, int x, int y, int unitType)
{
    QJsonObject entity;
    entity.insert(QStringLiteral("id"), QString::number(id));
    entity.insert(QStringLiteral("type"), 1);
    entity.insert(QStringLiteral("owner_id"), owner);
    entity.insert(QStringLiteral("x"), x);
    entity.insert(QStringLiteral("y"), y);
    entity.insert(QStringLiteral("health"), unitType == 1 ? 50 : 100);
    entity.insert(QStringLiteral("max_health"), unitType == 1 ? 50 : 100);
    entity.insert(QStringLiteral("unit_type"), unitType);
    entity.insert(QStringLiteral("state"), 0);
    return entity;
}

QJsonObject mainHallJson(quint64 id, int owner, int x, int y)
{
    QJsonObject entity;
    entity.insert(QStringLiteral("id"), QString::number(id));
    entity.insert(QStringLiteral("type"), 2);
    entity.insert(QStringLiteral("owner_id"), owner);
    entity.insert(QStringLiteral("x"), x);
    entity.insert(QStringLiteral("y"), y);
    entity.insert(QStringLiteral("health"), 500);
    entity.insert(QStringLiteral("max_health"), 500);
    entity.insert(QStringLiteral("building_type"), 1);
    entity.insert(QStringLiteral("width"), 3);
    entity.insert(QStringLiteral("height"), 3);
    return entity;
}

QJsonObject createGameStateJson()
{
    QJsonArray players;
    players.append(playerJson(1, QStringLiteral("Alice"), 0x55FF55, 120, 65));
    players.append(playerJson(2, QStringLiteral("Bob"), 0xFF5555, 80, 40));

    QJsonArray cells;
    cells.append(cellJson(0, 0, 0, true));

    QJsonObject resource;
    resource.insert(QStringLiteral("type"), 2);
    resource.insert(QStringLiteral("amount"), 90);
    QJsonObject resourceCell = cellJson(1, 1, 2, false);
    resourceCell.insert(QStringLiteral("resource"), resource);
    cells.append(resourceCell);

    QJsonObject hiddenCell;
    hiddenCell.insert(QStringLiteral("x"), 2);
    hiddenCell.insert(QStringLiteral("y"), 2);
    hiddenCell.insert(QStringLiteral("visible"), false);
    cells.append(hiddenCell);

    QJsonObject map;
    map.insert(QStringLiteral("width"), 4);
    map.insert(QStringLiteral("height"), 4);
    map.insert(QStringLiteral("cells"), cells);

    QJsonArray entities;
    entities.append(unitJson(11, 1, 0, 0, 1));
    entities.append(mainHallJson(22, 2, 2, 1));

    QJsonObject state;
    state.insert(QStringLiteral("type"), QStringLiteral("game_state"));
    state.insert(QStringLiteral("tick"), 7);
    state.insert(QStringLiteral("players"), players);
    state.insert(QStringLiteral("map"), map);
    state.insert(QStringLiteral("entities"), entities);
    return state;
}

QJsonObject createDeltaJson(int tick = 8)
{
    QJsonObject movedWorker;
    movedWorker.insert(QStringLiteral("id"), QStringLiteral("11"));
    movedWorker.insert(QStringLiteral("delta_type"), 1);
    movedWorker.insert(QStringLiteral("entity_type"), 1);
    movedWorker.insert(QStringLiteral("owner_id"), 1);
    movedWorker.insert(QStringLiteral("x"), 1);
    movedWorker.insert(QStringLiteral("y"), 0);
    movedWorker.insert(QStringLiteral("health"), 43);
    movedWorker.insert(QStringLiteral("max_health"), 50);
    movedWorker.insert(QStringLiteral("unit_type"), 1);
    movedWorker.insert(QStringLiteral("unit_state"), 1);
    movedWorker.insert(QStringLiteral("speed"), 1.0);
    movedWorker.insert(QStringLiteral("current_command_id"), 101);
    movedWorker.insert(QStringLiteral("position_changed"), true);
    movedWorker.insert(QStringLiteral("health_changed"), true);
    movedWorker.insert(QStringLiteral("state_changed"), true);
    movedWorker.insert(QStringLiteral("owner_changed"), false);

    QJsonObject addedWarrior = unitJson(33, 1, 2, 0, 2);
    addedWarrior.insert(QStringLiteral("delta_type"), 0);
    addedWarrior.insert(QStringLiteral("entity_type"), 1);
    addedWarrior.insert(QStringLiteral("unit_state"), 0);
    addedWarrior.insert(QStringLiteral("current_command_id"), -1);
    addedWarrior.insert(QStringLiteral("speed"), 1.5);

    QJsonObject removedHall;
    removedHall.insert(QStringLiteral("id"), QStringLiteral("22"));
    removedHall.insert(QStringLiteral("delta_type"), 2);

    QJsonArray entityDeltas;
    entityDeltas.append(movedWorker);
    entityDeltas.append(addedWarrior);
    entityDeltas.append(removedHall);

    QJsonArray addedIds;
    addedIds.append(QStringLiteral("33"));
    QJsonObject playerDelta;
    playerDelta.insert(QStringLiteral("id"), 1);
    playerDelta.insert(QStringLiteral("status"), 0);
    playerDelta.insert(QStringLiteral("resources_changed"), true);
    playerDelta.insert(QStringLiteral("status_changed"), false);
    playerDelta.insert(QStringLiteral("food"), 110);
    playerDelta.insert(QStringLiteral("stone"), 70);
    playerDelta.insert(QStringLiteral("added_entity_ids"), addedIds);
    playerDelta.insert(QStringLiteral("removed_entity_ids"), QJsonArray{});

    QJsonObject cellDelta = cellJson(1, 1, 2, false);
    cellDelta.insert(QStringLiteral("durability"), 200);
    cellDelta.insert(QStringLiteral("has_resource"), true);
    cellDelta.insert(QStringLiteral("resource_type"), 2);
    cellDelta.insert(QStringLiteral("resource_amount"), 70);
    cellDelta.insert(QStringLiteral("visible"), true);

    QJsonObject fogDelta;
    fogDelta.insert(QStringLiteral("x"), 2);
    fogDelta.insert(QStringLiteral("y"), 2);
    fogDelta.insert(QStringLiteral("visibility"), 2);

    QJsonObject delta;
    delta.insert(QStringLiteral("type"), QStringLiteral("delta"));
    delta.insert(QStringLiteral("tick"), tick);
    delta.insert(QStringLiteral("is_full_snapshot"), false);
    delta.insert(QStringLiteral("entity_deltas"), entityDeltas);
    delta.insert(QStringLiteral("player_deltas"), QJsonArray{playerDelta});
    delta.insert(QStringLiteral("cell_deltas"), QJsonArray{cellDelta});
    delta.insert(QStringLiteral("fog_deltas"), QJsonArray{fogDelta});
    return delta;
}

QJsonObject createFullSnapshotDeltaJson()
{
    QJsonObject worker = unitJson(77, 1, 3, 3, 1);
    worker.insert(QStringLiteral("delta_type"), 0);
    worker.insert(QStringLiteral("entity_type"), 1);
    worker.insert(QStringLiteral("unit_state"), 0);

    QJsonArray addedIds;
    addedIds.append(QStringLiteral("77"));
    QJsonObject playerDelta;
    playerDelta.insert(QStringLiteral("id"), 1);
    playerDelta.insert(QStringLiteral("status"), 0);
    playerDelta.insert(QStringLiteral("resources_changed"), true);
    playerDelta.insert(QStringLiteral("status_changed"), true);
    playerDelta.insert(QStringLiteral("food"), 200);
    playerDelta.insert(QStringLiteral("stone"), 150);
    playerDelta.insert(QStringLiteral("added_entity_ids"), addedIds);
    playerDelta.insert(QStringLiteral("removed_entity_ids"), QJsonArray{});

    QJsonObject visibleCell = cellJson(3, 3, 0, true);
    visibleCell.insert(QStringLiteral("durability"), 0);
    visibleCell.insert(QStringLiteral("has_resource"), false);
    visibleCell.insert(QStringLiteral("visible"), true);

    QJsonObject delta;
    delta.insert(QStringLiteral("type"), QStringLiteral("delta"));
    delta.insert(QStringLiteral("tick"), 20);
    delta.insert(QStringLiteral("is_full_snapshot"), true);
    delta.insert(QStringLiteral("entity_deltas"), QJsonArray{worker});
    delta.insert(QStringLiteral("player_deltas"), QJsonArray{playerDelta});
    delta.insert(QStringLiteral("cell_deltas"), QJsonArray{visibleCell});
    delta.insert(QStringLiteral("fog_deltas"), QJsonArray{});
    return delta;
}

bool waitForLine(QTcpSocket *socket, QByteArray *line, int timeoutMs = 2000)
{
    if (!socket) {
        return false;
    }

    QElapsedTimer timer;
    timer.start();
    while (!socket->canReadLine() && timer.elapsed() < timeoutMs) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        socket->waitForReadyRead(20);
    }

    if (!socket->canReadLine()) {
        return false;
    }
    *line = socket->readLine().trimmed();
    return !line->isEmpty();
}

void writeMessage(QTcpSocket *socket, const QJsonObject &object)
{
    socket->write(compact(object) + '\n');
    socket->flush();
}

}  // namespace

class ClientStateTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void applyGameState_buildsPlayableState();
    void applyDelta_updatesEntitiesPlayersAndMap();
    void applyDelta_fullSnapshotClearsOldState();
    void stateProcessor_requiresSnapshotBeforeIncrementalDelta();
    void stateProcessor_ignoresStaleDelta();
    void stateProcessor_appliesGameStateThenDelta();
    void networkClient_registrationLifecycleWorks();
    void networkClient_waitingForPlayersRestoresConnectedState();
    void mapView_clickAndDragSelectionWork();
};

void ClientStateTest::initTestCase()
{
    qRegisterMetaType<GameStatePtr>("strategium::client::GameStatePtr");
    qRegisterMetaType<QVector<quint64>>("QVector<quint64>");
}

void ClientStateTest::applyGameState_buildsPlayableState()
{
    ClientGameState state;
    state.applyGameStateJson(createGameStateJson());

    QCOMPARE(state.tick, 7);
    QCOMPARE(state.mapWidth, 4);
    QCOMPARE(state.mapHeight, 4);
    QVERIFY(state.hasMap());
    QCOMPARE(state.players.value(1).name, QStringLiteral("Alice"));
    QCOMPARE(state.players.value(1).food, 120);
    QCOMPARE(state.entities.value(11).unitType, UnitType::Worker);
    QCOMPARE(state.entities.value(22).buildingType, BuildingType::MainHall);

    const CellState *resourceCell = state.cellAt(1, 1);
    QVERIFY(resourceCell != nullptr);
    QVERIFY(resourceCell->hasResource);
    QCOMPARE(resourceCell->resourceAmount, 90);
    QCOMPARE(resourceCell->resourceType, ResourceType::Stone);

    const CellState *hiddenCell = state.cellAt(2, 2);
    QVERIFY(hiddenCell != nullptr);
    QVERIFY(!hiddenCell->visible);
    QVERIFY(!hiddenCell->explored);
}

void ClientStateTest::applyDelta_updatesEntitiesPlayersAndMap()
{
    ClientGameState state;
    state.applyGameStateJson(createGameStateJson());
    state.applyDeltaJson(createDeltaJson());

    QCOMPARE(state.tick, 8);
    QCOMPARE(state.entities.value(11).x, 1);
    QCOMPARE(state.entities.value(11).health, 43);
    QCOMPARE(state.entities.value(11).unitState, UnitState::Moving);
    QVERIFY(state.entities.contains(33));
    QVERIFY(!state.entities.contains(22));
    QCOMPARE(state.players.value(1).food, 110);
    QCOMPARE(state.players.value(1).stone, 70);
    QVERIFY(state.players.value(1).entityIds.contains(33));

    const CellState *resourceCell = state.cellAt(1, 1);
    QVERIFY(resourceCell != nullptr);
    QCOMPARE(resourceCell->resourceAmount, 70);

    const CellState *fogCell = state.cellAt(2, 2);
    QVERIFY(fogCell != nullptr);
    QVERIFY(fogCell->visible);
    QVERIFY(fogCell->explored);
}

void ClientStateTest::applyDelta_fullSnapshotClearsOldState()
{
    ClientGameState state;
    state.applyGameStateJson(createGameStateJson());
    state.applyDeltaJson(createFullSnapshotDeltaJson());

    QCOMPARE(state.tick, 20);
    QVERIFY(!state.entities.contains(11));
    QVERIFY(state.entities.contains(77));
    QCOMPARE(state.entities.value(77).x, 3);
    QCOMPARE(state.players.value(1).food, 200);

    const CellState *cell = state.cellAt(3, 3);
    QVERIFY(cell != nullptr);
    QVERIFY(cell->visible);
}

void ClientStateTest::stateProcessor_requiresSnapshotBeforeIncrementalDelta()
{
    StateProcessor processor;
    QSignalSpy updatedSpy(&processor, &StateProcessor::stateUpdated);
    QSignalSpy infoSpy(&processor, &StateProcessor::infoMessage);

    processor.processMessage(compact(createDeltaJson()));

    QCOMPARE(updatedSpy.count(), 0);
    QCOMPARE(infoSpy.count(), 1);
    QVERIFY(infoSpy.at(0).at(0).toString().contains(QStringLiteral("Ignoring incremental delta")));
}

void ClientStateTest::stateProcessor_ignoresStaleDelta()
{
    StateProcessor processor;
    QSignalSpy updatedSpy(&processor, &StateProcessor::stateUpdated);
    QSignalSpy infoSpy(&processor, &StateProcessor::infoMessage);

    processor.processMessage(compact(createGameStateJson()));
    processor.processMessage(compact(createDeltaJson()));
    QCOMPARE(updatedSpy.count(), 2);

    processor.processMessage(compact(createDeltaJson(8)));
    QCOMPARE(updatedSpy.count(), 2);
    QCOMPARE(infoSpy.count(), 1);
    QVERIFY(infoSpy.at(0).at(0).toString().contains(QStringLiteral("Ignoring stale delta")));
}

void ClientStateTest::stateProcessor_appliesGameStateThenDelta()
{
    StateProcessor processor;
    QSignalSpy updatedSpy(&processor, &StateProcessor::stateUpdated);
    QSignalSpy errorSpy(&processor, &StateProcessor::errorOccurred);

    processor.processMessage(compact(createGameStateJson()));
    processor.processMessage(compact(createDeltaJson()));

    QCOMPARE(updatedSpy.count(), 2);
    QCOMPARE(errorSpy.count(), 0);
    const auto finalState = qvariant_cast<GameStatePtr>(updatedSpy.at(1).at(0));
    QVERIFY(finalState);
    QCOMPARE(finalState->tick, 8);
    QVERIFY(finalState->entities.contains(33));
    QVERIFY(!finalState->entities.contains(22));
}

void ClientStateTest::networkClient_registrationLifecycleWorks()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    NetworkClient client;
    QSignalSpy connectedSpy(&client, &NetworkClient::connectedStateChanged);
    QSignalSpy registeredSpy(&client, &NetworkClient::registered);
    QSignalSpy ackSpy(&client, &NetworkClient::commandAcknowledged);
    QSignalSpy rawSpy(&client, &NetworkClient::rawGameMessageReceived);
    QSignalSpy errorSpy(&client, &NetworkClient::errorOccurred);

    client.connectToHost(QStringLiteral("127.0.0.1"), server.serverPort(), QStringLiteral("Tester"), 3);
    QVERIFY(server.waitForNewConnection(2000));
    QTcpSocket *peer = server.nextPendingConnection();
    QVERIFY(peer != nullptr);

    QByteArray registration;
    QVERIFY(waitForLine(peer, &registration));
    QJsonParseError parseError{};
    const QJsonDocument registrationDoc = QJsonDocument::fromJson(registration, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QCOMPARE(registrationDoc.object().value(QStringLiteral("type")).toString(), QStringLiteral("register"));
    QCOMPARE(registrationDoc.object().value(QStringLiteral("name")).toString(), QStringLiteral("Tester"));
    QCOMPARE(registrationDoc.object().value(QStringLiteral("room_id")).toInt(), 3);
    QCOMPARE(connectedSpy.count(), 0);

    QJsonObject registered;
    registered.insert(QStringLiteral("type"), QStringLiteral("registered"));
    registered.insert(QStringLiteral("player_id"), 5);
    registered.insert(QStringLiteral("room_id"), 3);
    registered.insert(QStringLiteral("status"), QStringLiteral("success"));
    writeMessage(peer, registered);

    QJsonObject roomJoined;
    roomJoined.insert(QStringLiteral("type"), QStringLiteral("room_joined"));
    roomJoined.insert(QStringLiteral("room_id"), 3);
    writeMessage(peer, roomJoined);

    QJsonObject commandAck;
    commandAck.insert(QStringLiteral("type"), QStringLiteral("command_ack"));
    commandAck.insert(QStringLiteral("message"), QStringLiteral("accepted"));
    writeMessage(peer, commandAck);
    writeMessage(peer, createGameStateJson());

    QVERIFY(registeredSpy.wait(2000));
    QTRY_COMPARE(ackSpy.count(), 1);
    QTRY_COMPARE(rawSpy.count(), 1);
    QVERIFY(!connectedSpy.isEmpty());
    QCOMPARE(connectedSpy.first().first().toBool(), true);
    QCOMPARE(errorSpy.count(), 0);

    QJsonObject moveCommand;
    moveCommand.insert(QStringLiteral("command"), QStringLiteral("move"));
    moveCommand.insert(QStringLiteral("unit_id"), QStringLiteral("11"));
    moveCommand.insert(QStringLiteral("x"), 3);
    moveCommand.insert(QStringLiteral("y"), 1);
    client.sendCommand(moveCommand);

    QByteArray commandPayload;
    QVERIFY(waitForLine(peer, &commandPayload));
    const QJsonDocument commandDoc = QJsonDocument::fromJson(commandPayload, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QCOMPARE(commandDoc.object().value(QStringLiteral("type")).toString(), QStringLiteral("command"));
    QCOMPARE(commandDoc.object().value(QStringLiteral("command")).toString(), QStringLiteral("move"));

    client.sendStartGame();
    QByteArray startPayload;
    QVERIFY(waitForLine(peer, &startPayload));
    const QJsonDocument startDoc = QJsonDocument::fromJson(startPayload, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QCOMPARE(startDoc.object().value(QStringLiteral("type")).toString(), QStringLiteral("start_game"));

    client.disconnectFromHost();
    QCoreApplication::processEvents();
    peer->deleteLater();
}

void ClientStateTest::networkClient_waitingForPlayersRestoresConnectedState()
{
    QTcpServer server;
    QVERIFY(server.listen(QHostAddress::LocalHost, 0));

    NetworkClient client;
    QSignalSpy connectedSpy(&client, &NetworkClient::connectedStateChanged);
    QSignalSpy waitingSpy(&client, &NetworkClient::waitingForPlayers);

    client.connectToHost(QStringLiteral("127.0.0.1"), server.serverPort(), QStringLiteral("Reconnect"), 2);
    QVERIFY(server.waitForNewConnection(2000));
    QTcpSocket *peer = server.nextPendingConnection();
    QVERIFY(peer != nullptr);

    QByteArray ignored;
    QVERIFY(waitForLine(peer, &ignored));

    QJsonObject waiting;
    waiting.insert(QStringLiteral("type"), QStringLiteral("waiting_for_players"));
    waiting.insert(QStringLiteral("message"), QStringLiteral("waiting_for_more_players"));
    writeMessage(peer, waiting);

    QVERIFY(waitingSpy.wait(2000));
    QVERIFY(!connectedSpy.isEmpty());
    QCOMPARE(connectedSpy.last().first().toBool(), true);
    peer->deleteLater();
}

void ClientStateTest::mapView_clickAndDragSelectionWork()
{
    auto state = GameStatePtr::create();
    state->applyGameStateJson(createGameStateJson());

    MapView view;
    view.setLocalPlayerId(1);
    view.setGameState(state);
    view.resize(view.sizeHint());
    view.show();
    QTest::qWait(50);

    QSignalSpy selectionSpy(&view, &MapView::selectionChanged);

    QTest::mouseClick(&view, Qt::LeftButton, Qt::NoModifier, QPoint(14, 14));
    QTRY_COMPARE(selectionSpy.count(), 1);
    QVector<quint64> clickSelection = qvariant_cast<QVector<quint64>>(selectionSpy.takeFirst().at(0));
    QCOMPARE(clickSelection.size(), 1);
    QCOMPARE(clickSelection.first(), quint64(11));

    auto secondUnit = state->entities.value(11);
    secondUnit.id = 44;
    secondUnit.x = 1;
    secondUnit.y = 1;
    state->entities.insert(44, secondUnit);
    state->players[1].entityIds.insert(44);
    view.setGameState(state);

    QTest::mousePress(&view, Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QTest::mouseMove(&view, QPoint(60, 60));
    QTest::mouseRelease(&view, Qt::LeftButton, Qt::NoModifier, QPoint(60, 60));

    QTRY_COMPARE(selectionSpy.count(), 1);
    QVector<quint64> dragSelection = qvariant_cast<QVector<quint64>>(selectionSpy.takeFirst().at(0));
    QCOMPARE(dragSelection.size(), 2);
    QVERIFY(dragSelection.contains(11));
    QVERIFY(dragSelection.contains(44));
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", QByteArray("offscreen"));
    QApplication app(argc, argv);
    ClientStateTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "client_state_test.moc"
