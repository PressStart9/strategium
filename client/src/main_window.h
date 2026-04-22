#pragma once

#include "client_state.h"
#include "client_types.h"
#include "map_view.h"
#include "minimap_widget.h"
#include "network_client.h"
#include "state_processor.h"

#include <QMainWindow>
#include <QThread>
#include <QTimer>

class QComboBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QScrollArea;
class QVBoxLayout;
class QSpinBox;
class QResizeEvent;

namespace strategium::client {

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void connectRequested(const QString &host, quint16 port, const QString &name, int roomId);
    void disconnectRequested();
    void sendCommandRequested(const QJsonObject &commandObject);
    void startGameRequested();

private slots:
    void toggleConnection();
    void onRegistered(int playerId, int roomId);
    void onStateUpdated(const GameStatePtr &state);
    void onNetworkError(const QString &message);
    void appendLog(const QString &message);
    void setConnected(bool connected);
    void onSelectionChanged(const QVector<quint64> &selected);
    void onMapActivated(int x, int y, Qt::MouseButton button);
    void showContextMenuForCell(int x, int y, const QPoint &globalPos);
    void queueMoveAction();
    void queueAttackAction();
    void queueGatherAction();
    void queueDigAction();
    void queueBuildMainHallAction();
    void queueBuildWallAction();
    void queueBuildStorageAction();
    void queueBuildBarracksAction();
    void produceWorker();
    void produceWarrior();
    void cancelCommands();
    void clearSelection();
    void zoomMapIn();
    void zoomMapOut();
    void fitMapToViewport();
    void requestStartGame();
    void onCountdownStarted(int seconds);
    void onCountdownCancelled();
    void onGameStarted();
    void onGameFinished(const QString &message);
    void onWaitingForPlayers();
    void onCountdownTick();

private:
    void setupThreads();
    void setupUi();
    void refreshUiFromState();
    void refreshSelectionInfo();
    void refreshCommandPanel();
    void updateActionLabel();
    QVector<EntityState> selectedEntities() const;
    QVector<quint64> selectedUnits() const;
    QVector<quint64> selectedWarriors() const;
    QVector<quint64> selectedWorkers() const;
    QVector<quint64> selectedBuildings() const;
    EntityState entityAtCellForAttack(int x, int y) const;
    bool canAfford(int foodCost, int stoneCost) const;
    void executePendingAction(int x, int y);
    void issueMoveCommand(int x, int y);
    void issueAttackCommand(quint64 targetId);
    void issueGatherCommand(int x, int y);
    void issueDigCommand(int x, int y);
    void issueBuildCommand(BuildingType type, int x, int y);
    void issueProduceCommand(UnitType type);
    QJsonObject commandObject(const QString &command) const;
protected:
    void resizeEvent(QResizeEvent *event) override;

    QThread m_networkThread;
    QThread m_stateThread;
    NetworkClient *m_networkClient = nullptr;
    StateProcessor *m_stateProcessor = nullptr;

    GameStatePtr m_state;
    QSet<quint64> m_selectedEntities;
    PendingAction m_pendingAction = PendingAction::None;
    int m_localPlayerId = -1;
    int m_roomId = -1;
    bool m_connected = false;

    QWidget *m_centralWidget = nullptr;
    QLineEdit *m_hostEdit = nullptr;
    QSpinBox *m_portSpin = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QSpinBox *m_roomSpin = nullptr;
    QPushButton *m_connectButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_playerInfoLabel = nullptr;
    QLabel *m_resourcesLabel = nullptr;
    QLabel *m_actionLabel = nullptr;
    QListWidget *m_selectionList = nullptr;
    QPlainTextEdit *m_logView = nullptr;
    MapView *m_mapView = nullptr;
    QScrollArea *m_mapScrollArea = nullptr;
    MinimapWidget *m_minimapWidget = nullptr;
    QScrollArea *m_commandScrollArea = nullptr;
    QWidget *m_commandContainer = nullptr;
    QVBoxLayout *m_commandLayout = nullptr;
    QLabel *m_commandHelpLabel = nullptr;
    QPushButton *m_moveButton = nullptr;
    QPushButton *m_attackButton = nullptr;
    QPushButton *m_gatherButton = nullptr;
    QPushButton *m_digButton = nullptr;
    QPushButton *m_buildHallButton = nullptr;
    QPushButton *m_buildWallButton = nullptr;
    QPushButton *m_buildStorageButton = nullptr;
    QPushButton *m_buildBarracksButton = nullptr;
    QPushButton *m_produceWorkerButton = nullptr;
    QPushButton *m_produceWarriorButton = nullptr;
    QPushButton *m_cancelCommandButton = nullptr;
    QPushButton *m_startGameButton = nullptr;
    bool m_autoFitPending = true;
    bool m_gameRunning = false;
    int m_countdownSecondsRemaining = 0;
    QTimer m_countdownTimer;
};

}  // namespace strategium::client
