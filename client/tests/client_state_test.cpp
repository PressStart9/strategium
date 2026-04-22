#include "client_state.h"
#include "map_view.h"
#include "network_client.h"
#include "state_processor.h"

#include <QApplication>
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

QJsonObject createGameStateJson()
{
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("game_state")},
        {QStringLiteral("tick"), 7},
        {QStringLiteral("players"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("id"), 1},
                 {QStringLiteral("name"), QStringLiteral("Alice")},
                 {QStringLiteral("color"), 0x00FF00},
                 {QStringLiteral("status"), 0},
                 {QStringLiteral("resources"), QJsonObject{
                      {QStringLiteral("food"), 120},
                      {QStringLiteral("stone"), 65},
                  }},
             },
             QJsonObject{
                 {QStringLiteral("id"), 2},
                 {QStringLiteral("name"), QStringLiteral("Bob")},
                 {QStringLiteral("color"), 0xFF0000},
                 {QStringLiteral("status"), 0},
                 {QStringLiteral("resources"), QJsonObject{
                      {QStringLiteral("food"), 80},
                      {QStringLiteral("stone"), 40},
                  }},
             },
         }},
        {QStringLiteral("map"), QJsonObject{
             {QStringLiteral("width"), 4},
             {QStringLiteral("height"), 4},
             {QStringLiteral("cells"), QJsonArray{
                  QJsonObject{
                      {QStringLiteral("x"), 0},
                      {QStringLiteral("y"), 0},
                      {QStringLiteral("type"), 0},
                      {QStringLiteral("passable"), true},
                  },
                  QJsonObject{
                      {QStringLiteral("x"), 1},
                      {QStringLiteral("y"), 1},
                      {QStringLiteral("type"), 2},
                      {QStringLiteral("passable"), false},
                      {QStringLiteral("resource"), QJsonObject{
                           {QStringLiteral("type"), 2},
                           {QStringLiteral("amount"), 90},
                       }},
                  },
                  QJsonObject{
                      {QStringLiteral("x"), 2},
                      {QStringLiteral("y"), 2},
                      {QStringLiteral("visible"), false},
                  },
              }},
         }},
        {QStringLiteral("entities"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("id"), QStringLiteral("11")},
                 {QStringLiteral("type"), 1},
                 {QStringLiteral("owner_id"), 1},
                 {QStringLiteral("x"), 0},
                 {QStringLiteral("y"), 0},
                 {QStringLiteral("health"), 50},
                 {QStringLiteral("max_health"), 50},
                 {QStringLiteral("unit_type"), 1},
                 {QStringLiteral("state"), 0},
             },
             QJsonObject{
                 {QStringLiteral("id"), QStringLiteral("22")},
                 {QStringLiteral("type"), 2},
                 {QStringLiteral("owner_id"), 2},
                 {QStringLiteral("x"), 2},
                 {QStringLiteral("y"), 1},
                 {QStringLiteral("health"), 500},
                 {QStringLiteral("max_health"), 500},
                 {QStringLiteral("building_type"), 1},
                 {QStringLiteral("width"), 3},
                 {QStringLiteral("height"), 3},
             },
         }},
    };
}

QJsonObject createDeltaJson()
{
    return QJsonObject{
        {QStringLiteral("type"), QStringLiteral("delta")},
        {QStringLiteral("tick"), 8},
        {QStringLiteral("is_full_snapshot"), false},
        {QStringLiteral("entity_deltas"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("id"), QStringLiteral("11")},
                 {QStringLiteral("delta_type"), 1},
                 {QStringLiteral("entity_type"), 1},
                 {QStringLiteral("owner_id"), 1},
                 {QStringLiteral("x"), 1},
                 {QStringLiteral("y"), 0},
                 {QStringLiteral("health"), 43},
                 {QStringLiteral("max_health"), 50},
                 {QStringLiteral("unit_type"), 1},
                 {QStringLiteral("unit_state"), 1},
                 {QStringLiteral("speed"), 1.0},
                 {QStringLiteral("current_command_id"), 101},
                 {QStringLiteral("position_changed"), true},
                 {QStringLiteral("health_changed"), true},
                 {QStringLiteral("state_changed"), true},
                 {QStringLiteral("owner_changed"), false},
             },
             QJsonObject{
                 {QStringLiteral("id"), QStringLiteral("33")},
                 {QStringLiteral("delta_type"), 0},
                 {QStringLiteral("entity_type"), 1},
                 {QStringLiteral("owner_id"), 1},
                 {QStringLiteral("x"), 2},
                 {QStringLiteral("y"), 0},
                 {QStringLiteral("health"), 100},
                 {QStringLiteral("max_health"), 100},
                 {QStringLiteral("unit_type"), 2},
                 {QStringLiteral("unit_state"), 0},
                 {QStringLiteral("speed"), 1.5},
                 {QStringLiteral("current_command_id"), -1},
             },
             QJsonObject{
                 {QStringLiteral("id"), QStringLiteral("22")},
                 {QStringLiteral("delta_type"), 2},
             },
         }},
        {QStringLiteral("player_deltas"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("id"), 1},
                 {QStringLiteral("status"), 0},
                 {QStringLiteral("resources_changed"), true},
                 {QStringLiteral("status_changed"), false},
                 {QStringLiteral("food"), 110},
                 {QStringLiteral("stone"), 70},
                 {QStringLiteral("added_entity_ids"), QJsonArray{QStringLiteral("33")}},
                 {QStringLiteral("removed_entity_ids"), QJsonArray{}},
             },
         }},
        {QStringLiteral("cell_deltas"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("x"), 1},
                 {QStringLiteral("y"), 1},
                 {QStringLiteral("type"), 2},
                 {QStringLiteral("passable"), false},
                 {QStringLiteral("durability"), 200},
                 {QStringLiteral("has_resource"), true},
                 {QStringLiteral("resource_type"), 2},
                 {QStringLiteral("resource_amount"), 70},
                 {QStringLiteral("visible"), true},
             },
         }},
        {QStringLiteral("fog_deltas"), QJsonArray{
             QJsonObject{
                 {QStringLiteral("x"), 2},
                 {QStringLiteral("y"), 2},
                 {QStringLiteral("visibility"), 2},
             },
         }},
    };
}

}  // namespace

class ClientStateTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void applyGameState_buildsPlayableState();
    void applyDelta_updatesEntitiesPlayersAndMap();
    void stateProcessor_emitsUpdatedState();
    void networkClient_registersAndParsesMessages();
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
    QVERIFY(state.players.contains(1));
    QCOMPARE(state.players.value(1).name, QStringLiteral("Alice"));
    QCOMPARE(state.players.value(1).food, 120);
    QVERIFY(state.entities.contains(11));
    QVERIFY(state.entities.contains(22));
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

    const QVector<quint64> idsAtOrigin = state.entityIdsAt(0, 0);
    QCOMPARE(idsAtOrigin.size(), 1);
    QCOMPARE(idsAtOrigin.first(), quint64(11));
}

void ClientStateTest::applyDelta_updatesEntitiesPlayersAndMap()
{
    ClientGameState state;
    state.applyGameStateJson(createGameStateJson());
    state.applyDeltaJson(createDeltaJson());

    QCOMPARE(state.tick, 8);
    QVERIFY(state.entities.contains(11));
    QCOMPARE(state.entities.value(11).x, 1);
    QCOMPARE(state.entities.value(11).health, 43);
    QCOMPARE(state.entities.value(11).unitState, UnitState::Moving);

    QVERIFY(state.entities.contains(33));
    QCOMPARE(state.entities.value(33).unitType, UnitType::Warrior);
    QVERIFY(!state.entities.contains(22));

    QVERIFY(state.players.contains(1));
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

void ClientStateTest::stateProcessor_emitsUpdatedState()
{
    StateProcessor processor;
    QSignalSpy updatedSpy(&processor, &StateProcessor::stateUpdated);
    QSignalSpy errorSpy(&processor, &StateProcessor::errorOccurred);

    processor.processMessage(compact(createGameStateJson()));
    QCOMPARE(updatedSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    const auto firstState = qvariant_cast<GameStatePtr>(updatedSpy.at(0).at(0));
    QVERIFY(firstState);
    QCOMPARE(firstState->tick, 7);

    processor.processMessage(compact(createDeltaJson()));
    QCOMPARE(updatedSpy.count(), 2);

    const auto secondState = qvariant_cast<GameStatePtr>(updatedSpy.at(1).at(0));
    QVERIFY(secondState);
    QCOMPARE(secondState->tick, 8);
    QVERIFY(secondState->entities.contains(33));

    processor.processMessage(QByteArrayLiteral("{broken json"));
    QCOMPARE(errorSpy.count(), 1);
}

void ClientStateTest::networkClient_registersAndParsesMessages()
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

    QTRY_VERIFY(server.hasPendingConnections());
    QTRY_VERIFY(connectedSpy.count() >= 1);
    QTcpSocket *peer = server.nextPendingConnection();
    QVERIFY(peer != nullptr);
    QTRY_VERIFY(peer->bytesAvailable() > 0 || peer->waitForReadyRead(200));

    const QByteArray registration = peer->readLine().trimmed();
    QJsonParseError parseError{};
    const QJsonDocument registrationDoc = QJsonDocument::fromJson(registration, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QVERIFY(registrationDoc.isObject());
    QCOMPARE(registrationDoc.object().value(QStringLiteral("type")).toString(), QStringLiteral("register"));
    QCOMPARE(registrationDoc.object().value(QStringLiteral("name")).toString(), QStringLiteral("Tester"));
    QCOMPARE(registrationDoc.object().value(QStringLiteral("room_id")).toInt(), 3);

    peer->write(compact(QJsonObject{
                    {QStringLiteral("type"), QStringLiteral("registered")},
                    {QStringLiteral("player_id"), 5},
                    {QStringLiteral("room_id"), 3},
                    {QStringLiteral("status"), QStringLiteral("success")},
                }) +
                '\n');
    peer->write(compact(QJsonObject{
                    {QStringLiteral("type"), QStringLiteral("command_ack")},
                    {QStringLiteral("message"), QStringLiteral("accepted")},
                }) +
                '\n');
    peer->write(compact(createGameStateJson()) + '\n');
    peer->flush();

    QTRY_COMPARE(registeredSpy.count(), 1);
    QTRY_COMPARE(ackSpy.count(), 1);
    QTRY_COMPARE(rawSpy.count(), 1);
    QCOMPARE(errorSpy.count(), 0);

    QJsonObject moveCommand{
        {QStringLiteral("command"), QStringLiteral("move")},
        {QStringLiteral("unit_id"), QStringLiteral("11")},
        {QStringLiteral("x"), 3},
        {QStringLiteral("y"), 1},
    };
    client.sendCommand(moveCommand);

    QTRY_VERIFY(peer->bytesAvailable() > 0 || peer->waitForReadyRead(200));
    const QByteArray commandPayload = peer->readLine().trimmed();
    const QJsonDocument commandDoc = QJsonDocument::fromJson(commandPayload, &parseError);
    QCOMPARE(parseError.error, QJsonParseError::NoError);
    QVERIFY(commandDoc.isObject());
    QCOMPARE(commandDoc.object().value(QStringLiteral("type")).toString(), QStringLiteral("command"));
    QCOMPARE(commandDoc.object().value(QStringLiteral("command")).toString(), QStringLiteral("move"));
    QCOMPARE(commandDoc.object().value(QStringLiteral("x")).toInt(), 3);
    QCOMPARE(commandDoc.object().value(QStringLiteral("y")).toInt(), 1);

    client.disconnectFromHost();
    QTRY_VERIFY(!peer->isOpen() || connectedSpy.count() >= 2);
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
