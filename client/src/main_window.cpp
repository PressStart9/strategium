#include "main_window.h"

#include <QAction>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRandomGenerator>
#include <QResizeEvent>
#include <QScrollArea>
#include <QScrollBar>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

namespace strategium::client {

namespace {

QString pendingActionName(PendingAction action)
{
    switch (action) {
    case PendingAction::None: return QStringLiteral("None");
    case PendingAction::Move: return QStringLiteral("Move");
    case PendingAction::Attack: return QStringLiteral("Attack");
    case PendingAction::Gather: return QStringLiteral("Gather");
    case PendingAction::Dig: return QStringLiteral("Dig");
    case PendingAction::BuildMainHall: return QStringLiteral("Build Main Hall");
    case PendingAction::BuildWall: return QStringLiteral("Build Wall");
    case PendingAction::BuildStorage: return QStringLiteral("Build Storage");
    case PendingAction::BuildBarracks: return QStringLiteral("Build Barracks");
    }
    return QStringLiteral("Unknown");
}

}  // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("Strategium Client"));
    setupThreads();
    setupUi();
    updateActionLabel();
}

MainWindow::~MainWindow()
{
    emit disconnectRequested();

    m_networkThread.quit();
    m_networkThread.wait();

    m_stateThread.quit();
    m_stateThread.wait();
}

void MainWindow::setupThreads()
{
    m_networkClient = new NetworkClient;
    m_stateProcessor = new StateProcessor;

    m_networkClient->moveToThread(&m_networkThread);
    m_stateProcessor->moveToThread(&m_stateThread);

    connect(&m_networkThread, &QThread::finished, m_networkClient, &QObject::deleteLater);
    connect(&m_stateThread, &QThread::finished, m_stateProcessor, &QObject::deleteLater);

    connect(this, &MainWindow::connectRequested, m_networkClient, &NetworkClient::connectToHost, Qt::QueuedConnection);
    connect(this, &MainWindow::disconnectRequested, m_networkClient, &NetworkClient::disconnectFromHost, Qt::QueuedConnection);
    connect(this, &MainWindow::sendCommandRequested, m_networkClient, &NetworkClient::sendCommand, Qt::QueuedConnection);
    connect(this, &MainWindow::startGameRequested, m_networkClient, &NetworkClient::sendStartGame, Qt::QueuedConnection);

    connect(m_networkClient, &NetworkClient::rawGameMessageReceived, m_stateProcessor, &StateProcessor::processMessage, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::connectedStateChanged, m_stateProcessor, [this](bool connected) {
        if (!connected) {
            m_stateProcessor->reset();
        }
    }, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::gameFinished, m_stateProcessor, [this](const QString &) {
        m_stateProcessor->reset();
    }, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::waitingForPlayers, m_stateProcessor, &StateProcessor::reset, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::registered, this, &MainWindow::onRegistered, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::commandAcknowledged, this, [this]() {
        appendLog(QStringLiteral("Command acknowledged by server queue."));
    }, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::connectedStateChanged, this, &MainWindow::setConnected, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::startCountdown, this, &MainWindow::onCountdownStarted, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::startCountdownCancelled, this, &MainWindow::onCountdownCancelled, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::gameStarted, this, &MainWindow::onGameStarted, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::gameFinished, this, &MainWindow::onGameFinished, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::waitingForPlayers, this, &MainWindow::onWaitingForPlayers, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::errorOccurred, this, &MainWindow::onNetworkError, Qt::QueuedConnection);
    connect(m_networkClient, &NetworkClient::infoMessage, this, &MainWindow::appendLog, Qt::QueuedConnection);

    connect(m_stateProcessor, &StateProcessor::stateUpdated, this, &MainWindow::onStateUpdated, Qt::QueuedConnection);
    connect(m_stateProcessor, &StateProcessor::infoMessage, this, &MainWindow::appendLog, Qt::QueuedConnection);
    connect(m_stateProcessor, &StateProcessor::errorOccurred, this, &MainWindow::onNetworkError, Qt::QueuedConnection);

    m_networkThread.start();
    m_stateThread.start();

    m_countdownTimer.setInterval(1000);
    connect(&m_countdownTimer, &QTimer::timeout, this, &MainWindow::onCountdownTick);
}

void MainWindow::setupUi()
{
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);

    auto *rootLayout = new QVBoxLayout(m_centralWidget);

    auto *connectionBox = new QGroupBox(QStringLiteral("Connection"), m_centralWidget);
    auto *connectionLayout = new QHBoxLayout(connectionBox);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), connectionBox);
    m_portSpin = new QSpinBox(connectionBox);
    m_portSpin->setRange(1, 65535);
    m_portSpin->setValue(8080);
    const int randomSuffix = static_cast<int>(QRandomGenerator::global()->bounded(1000, 10000));
    m_nameEdit = new QLineEdit(QStringLiteral("QtCommander%1").arg(randomSuffix), connectionBox);
    m_roomSpin = new QSpinBox(connectionBox);
    m_roomSpin->setRange(1, 9999);
    m_roomSpin->setValue(1);
    m_connectButton = new QPushButton(QStringLiteral("Connect"), connectionBox);

    connectionLayout->addWidget(new QLabel(QStringLiteral("Host:"), connectionBox));
    connectionLayout->addWidget(m_hostEdit);
    connectionLayout->addWidget(new QLabel(QStringLiteral("Port:"), connectionBox));
    connectionLayout->addWidget(m_portSpin);
    connectionLayout->addWidget(new QLabel(QStringLiteral("Name:"), connectionBox));
    connectionLayout->addWidget(m_nameEdit);
    connectionLayout->addWidget(new QLabel(QStringLiteral("Room:"), connectionBox));
    connectionLayout->addWidget(m_roomSpin);
    connectionLayout->addWidget(m_connectButton);

    auto *contentSplitter = new QSplitter(Qt::Horizontal, m_centralWidget);
    contentSplitter->setChildrenCollapsible(false);

    auto *leftPane = new QWidget(contentSplitter);
    auto *leftLayout = new QVBoxLayout(leftPane);
    m_mapView = new MapView(leftPane);
    auto *mapToolbar = new QHBoxLayout;
    auto *zoomOutButton = new QPushButton(QStringLiteral("-"), leftPane);
    auto *zoomInButton = new QPushButton(QStringLiteral("+"), leftPane);
    auto *fitButton = new QPushButton(QStringLiteral("Fit"), leftPane);
    auto *zoomHint = new QLabel(QStringLiteral("Ctrl + wheel to zoom"), leftPane);
    zoomOutButton->setFixedWidth(36);
    zoomInButton->setFixedWidth(36);
    mapToolbar->addWidget(zoomOutButton);
    mapToolbar->addWidget(zoomInButton);
    mapToolbar->addWidget(fitButton);
    mapToolbar->addWidget(zoomHint);
    mapToolbar->addStretch(1);
    leftLayout->addLayout(mapToolbar);

    m_mapScrollArea = new QScrollArea(leftPane);
    m_mapScrollArea->setWidgetResizable(false);
    m_mapScrollArea->setBackgroundRole(QPalette::Dark);
    m_mapScrollArea->setWidget(m_mapView);
    leftLayout->addWidget(m_mapScrollArea, 1);

    m_statusLabel = new QLabel(QStringLiteral("Disconnected"), leftPane);
    leftLayout->addWidget(m_statusLabel);

    auto *rightPane = new QWidget(contentSplitter);
    rightPane->setMinimumWidth(360);
    auto *rightLayout = new QVBoxLayout(rightPane);

    auto *playerBox = new QGroupBox(QStringLiteral("Player"), rightPane);
    auto *playerLayout = new QVBoxLayout(playerBox);
    m_playerInfoLabel = new QLabel(QStringLiteral("Player: not registered"), playerBox);
    m_resourcesLabel = new QLabel(QStringLiteral("Resources: food 0, stone 0"), playerBox);
    m_actionLabel = new QLabel(QStringLiteral("Action: None"), playerBox);
    playerLayout->addWidget(m_playerInfoLabel);
    playerLayout->addWidget(m_resourcesLabel);
    playerLayout->addWidget(m_actionLabel);

    auto *selectionBox = new QGroupBox(QStringLiteral("Selection"), rightPane);
    auto *selectionLayout = new QVBoxLayout(selectionBox);
    m_selectionList = new QListWidget(selectionBox);
    m_selectionList->setMinimumHeight(0);
    m_selectionList->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_selectionList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *clearSelectionButton = new QPushButton(QStringLiteral("Clear Selection"), selectionBox);
    selectionLayout->addWidget(m_selectionList);
    selectionLayout->addWidget(clearSelectionButton);

    auto *commandBox = new QGroupBox(QStringLiteral("Commands"), rightPane);
    auto *commandOuterLayout = new QVBoxLayout(commandBox);
    m_commandScrollArea = new QScrollArea(commandBox);
    m_commandScrollArea->setWidgetResizable(true);
    m_commandScrollArea->setMinimumHeight(180);
    m_commandScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_commandScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_commandContainer = new QWidget(m_commandScrollArea);
    m_commandLayout = new QVBoxLayout(m_commandContainer);
    m_commandLayout->setContentsMargins(6, 6, 6, 6);
    m_commandLayout->setSpacing(6);
    m_commandLayout->setSizeConstraint(QLayout::SetMinAndMaxSize);
    m_commandHelpLabel = new QLabel(QStringLiteral("Select units or buildings to see available actions."), m_commandContainer);
    m_commandHelpLabel->setWordWrap(true);
    m_commandLayout->addWidget(m_commandHelpLabel);

    m_moveButton = new QPushButton(QStringLiteral("Move"), m_commandContainer);
    m_attackButton = new QPushButton(QStringLiteral("Attack"), m_commandContainer);
    m_gatherButton = new QPushButton(QStringLiteral("Gather Resource"), m_commandContainer);
    m_digButton = new QPushButton(QStringLiteral("Dig Wall"), m_commandContainer);
    m_buildHallButton = new QPushButton(QStringLiteral("Build Main Hall"), m_commandContainer);
    m_buildWallButton = new QPushButton(QStringLiteral("Build Wall"), m_commandContainer);
    m_buildStorageButton = new QPushButton(QStringLiteral("Build Storage"), m_commandContainer);
    m_buildBarracksButton = new QPushButton(QStringLiteral("Build Barracks"), m_commandContainer);
    m_produceWorkerButton = new QPushButton(QStringLiteral("Produce Worker"), m_commandContainer);
    m_produceWarriorButton = new QPushButton(QStringLiteral("Produce Warrior"), m_commandContainer);
    m_cancelCommandButton = new QPushButton(QStringLiteral("Cancel Active Commands"), m_commandContainer);
    m_startGameButton = new QPushButton(QStringLiteral("Start Match (5s countdown)"), m_commandContainer);

    const QList<QPushButton *> commandButtons{
        m_startGameButton,
        m_moveButton,
        m_attackButton,
        m_gatherButton,
        m_digButton,
        m_buildHallButton,
        m_buildWallButton,
        m_buildStorageButton,
        m_buildBarracksButton,
        m_produceWorkerButton,
        m_produceWarriorButton,
        m_cancelCommandButton
    };
    for (QPushButton *button : commandButtons) {
        button->setMinimumHeight(34);
        button->setVisible(false);
        m_commandLayout->addWidget(button);
    }
    m_commandLayout->addStretch(1);
    m_commandScrollArea->setWidget(m_commandContainer);
    commandOuterLayout->addWidget(m_commandScrollArea);

    auto *minimapBox = new QGroupBox(QStringLiteral("Minimap"), rightPane);
    auto *minimapLayout = new QVBoxLayout(minimapBox);
    m_minimapWidget = new MinimapWidget(minimapBox);
    m_minimapWidget->setMinimumSize(150, 150);
    m_minimapWidget->setMaximumSize(220, 220);
    minimapLayout->addWidget(m_minimapWidget);

    auto *logBox = new QGroupBox(QStringLiteral("Log"), rightPane);
    auto *logLayout = new QVBoxLayout(logBox);
    m_logView = new QPlainTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(1000);
    m_logView->setLineWrapMode(QPlainTextEdit::WidgetWidth);
    logLayout->addWidget(m_logView);

    auto *selectionLogSplitter = new QSplitter(Qt::Vertical, rightPane);
    selectionLogSplitter->setChildrenCollapsible(false);
    selectionLogSplitter->addWidget(selectionBox);
    selectionLogSplitter->addWidget(logBox);
    selectionLogSplitter->setStretchFactor(0, 2);
    selectionLogSplitter->setStretchFactor(1, 3);
    selectionLogSplitter->setSizes({260, 360});

    rightLayout->addWidget(playerBox);
    rightLayout->addWidget(commandBox);
    rightLayout->addWidget(minimapBox);
    rightLayout->addWidget(selectionLogSplitter, 1);

    contentSplitter->addWidget(leftPane);
    contentSplitter->addWidget(rightPane);
    contentSplitter->setStretchFactor(0, 3);
    contentSplitter->setStretchFactor(1, 1);
    contentSplitter->setSizes({1200, 420});

    rootLayout->addWidget(connectionBox);
    rootLayout->addWidget(contentSplitter, 1);

    connect(m_connectButton, &QPushButton::clicked, this, &MainWindow::toggleConnection);
    connect(clearSelectionButton, &QPushButton::clicked, this, &MainWindow::clearSelection);
    connect(m_moveButton, &QPushButton::clicked, this, &MainWindow::queueMoveAction);
    connect(m_attackButton, &QPushButton::clicked, this, &MainWindow::queueAttackAction);
    connect(m_gatherButton, &QPushButton::clicked, this, &MainWindow::queueGatherAction);
    connect(m_digButton, &QPushButton::clicked, this, &MainWindow::queueDigAction);
    connect(m_buildHallButton, &QPushButton::clicked, this, &MainWindow::queueBuildMainHallAction);
    connect(m_buildWallButton, &QPushButton::clicked, this, &MainWindow::queueBuildWallAction);
    connect(m_buildStorageButton, &QPushButton::clicked, this, &MainWindow::queueBuildStorageAction);
    connect(m_buildBarracksButton, &QPushButton::clicked, this, &MainWindow::queueBuildBarracksAction);
    connect(m_produceWorkerButton, &QPushButton::clicked, this, &MainWindow::produceWorker);
    connect(m_produceWarriorButton, &QPushButton::clicked, this, &MainWindow::produceWarrior);
    connect(m_cancelCommandButton, &QPushButton::clicked, this, &MainWindow::cancelCommands);
    connect(m_startGameButton, &QPushButton::clicked, this, &MainWindow::requestStartGame);
    connect(zoomInButton, &QPushButton::clicked, this, &MainWindow::zoomMapIn);
    connect(zoomOutButton, &QPushButton::clicked, this, &MainWindow::zoomMapOut);
    connect(fitButton, &QPushButton::clicked, this, &MainWindow::fitMapToViewport);

    connect(m_mapView, &MapView::selectionChanged, this, &MainWindow::onSelectionChanged);
    connect(m_mapView, &MapView::mapCellActivated, this, &MainWindow::onMapActivated);
    connect(m_mapView, &MapView::contextMenuRequested, this, &MainWindow::showContextMenuForCell);

    refreshCommandPanel();
}

void MainWindow::toggleConnection()
{
    if (m_connected) {
        emit disconnectRequested();
        return;
    }

    emit connectRequested(m_hostEdit->text().trimmed(),
                          static_cast<quint16>(m_portSpin->value()),
                          m_nameEdit->text().trimmed(),
                          m_roomSpin->value());
}

void MainWindow::onRegistered(int playerId, int roomId)
{
    setConnected(true);
    m_localPlayerId = playerId;
    m_roomId = roomId;
    m_mapView->setLocalPlayerId(playerId);
    m_minimapWidget->setLocalPlayerId(playerId);
    m_gameRunning = false;
    m_countdownSecondsRemaining = 0;
    m_countdownTimer.stop();
    m_statusLabel->setText(QStringLiteral("Waiting for players"));
    appendLog(QStringLiteral("Client registered as player %1 in room %2.").arg(playerId).arg(roomId));
    refreshUiFromState();
}

void MainWindow::onStateUpdated(const GameStatePtr &state)
{
    m_state = state;

    QSet<quint64> filtered;
    for (quint64 id : m_selectedEntities) {
        if (m_state && m_state->entities.contains(id)) {
            filtered.insert(id);
        }
    }
    m_selectedEntities = filtered;

    m_mapView->setGameState(state);
    m_mapView->setSelectedEntities(m_selectedEntities);
    m_minimapWidget->setGameState(state);
    if (m_autoFitPending) {
        fitMapToViewport();
    }
    refreshUiFromState();
}

void MainWindow::onNetworkError(const QString &message)
{
    appendLog(QStringLiteral("Error: %1").arg(message));
    statusBar()->showMessage(message, 5000);
}

void MainWindow::appendLog(const QString &message)
{
    m_logView->appendPlainText(message);
    auto *scrollBar = m_logView->verticalScrollBar();
    if (scrollBar) {
        scrollBar->setValue(scrollBar->maximum());
    }
}

void MainWindow::setConnected(bool connected)
{
    m_connected = connected;
    m_connectButton->setText(connected ? QStringLiteral("Disconnect") : QStringLiteral("Connect"));
    m_statusLabel->setText(connected ? QStringLiteral("Connected") : QStringLiteral("Disconnected"));
    if (!connected) {
        m_localPlayerId = -1;
        m_roomId = -1;
        m_selectedEntities.clear();
        m_pendingAction = PendingAction::None;
        m_mapView->setSelectedEntities(m_selectedEntities);
        m_mapView->setTargetingMode(false);
        m_autoFitPending = true;
        m_gameRunning = false;
        m_countdownTimer.stop();
        m_countdownSecondsRemaining = 0;
        updateActionLabel();
    }
    refreshCommandPanel();
}

void MainWindow::onSelectionChanged(const QVector<quint64> &selected)
{
    m_selectedEntities.clear();
    for (quint64 id : selected) {
        m_selectedEntities.insert(id);
    }
    m_mapView->setSelectedEntities(m_selectedEntities);
    refreshSelectionInfo();
}

void MainWindow::onMapActivated(int x, int y, Qt::MouseButton button)
{
    if (button == Qt::LeftButton && m_pendingAction != PendingAction::None) {
        executePendingAction(x, y);
    }
}

void MainWindow::showContextMenuForCell(int x, int y, const QPoint &globalPos)
{
    QMenu menu(this);

    if (m_connected && !m_gameRunning && m_countdownSecondsRemaining == 0) {
        QAction *startAction = menu.addAction(QStringLiteral("Start Match (5s countdown)"));
        connect(startAction, &QAction::triggered, this, &MainWindow::requestStartGame);
        menu.addSeparator();
    }

    if (!selectedUnits().isEmpty()) {
        QAction *moveAction = menu.addAction(QStringLiteral("Move Here"));
        connect(moveAction, &QAction::triggered, this, [this, x, y]() { issueMoveCommand(x, y); });
    }

    const EntityState attackTarget = entityAtCellForAttack(x, y);
    if (attackTarget.id != 0 && !selectedUnits().isEmpty()) {
        QAction *attackAction = menu.addAction(QStringLiteral("Attack Target"));
        connect(attackAction, &QAction::triggered, this, [this, attackTarget]() { issueAttackCommand(attackTarget.id); });
    }

    if (!selectedWorkers().isEmpty() && m_state) {
        const CellState *cell = m_state->cellAt(x, y);
        if (cell && cell->hasResource) {
            const QString gatherTitle = cell->resourceType == ResourceType::Food
                                            ? QStringLiteral("Gather Food")
                                            : QStringLiteral("Gather Stone");
            QAction *gatherAction = menu.addAction(gatherTitle);
            connect(gatherAction, &QAction::triggered, this, [this, x, y]() { issueGatherCommand(x, y); });
        }
        if (cell && cell->type == CellType::Wall) {
            QAction *digAction = menu.addAction(QStringLiteral("Dig Wall"));
            connect(digAction, &QAction::triggered, this, [this, x, y]() { issueDigCommand(x, y); });
        }

        if (cell && cell->passable) {
            QMenu *buildMenu = menu.addMenu(QStringLiteral("Build"));
            QAction *hallAction = buildMenu->addAction(QStringLiteral("Main Hall"));
            QAction *wallAction = buildMenu->addAction(QStringLiteral("Wall"));
            QAction *storageAction = buildMenu->addAction(QStringLiteral("Storage"));
            QAction *barracksAction = buildMenu->addAction(QStringLiteral("Barracks"));
            connect(hallAction, &QAction::triggered, this, [this, x, y]() { issueBuildCommand(BuildingType::MainHall, x, y); });
            connect(wallAction, &QAction::triggered, this, [this, x, y]() { issueBuildCommand(BuildingType::Wall, x, y); });
            connect(storageAction, &QAction::triggered, this, [this, x, y]() { issueBuildCommand(BuildingType::Storage, x, y); });
            connect(barracksAction, &QAction::triggered, this, [this, x, y]() { issueBuildCommand(BuildingType::Barracks, x, y); });
        }
    }

    if (!selectedBuildings().isEmpty()) {
        QAction *produceWorkerAction = menu.addAction(QStringLiteral("Produce Worker"));
        QAction *produceWarriorAction = menu.addAction(QStringLiteral("Produce Warrior"));
        connect(produceWorkerAction, &QAction::triggered, this, &MainWindow::produceWorker);
        connect(produceWarriorAction, &QAction::triggered, this, &MainWindow::produceWarrior);
    }

    if (!m_selectedEntities.isEmpty()) {
        QAction *cancelAction = menu.addAction(QStringLiteral("Cancel Active Command(s)"));
        connect(cancelAction, &QAction::triggered, this, &MainWindow::cancelCommands);
    }

    if (!menu.actions().isEmpty()) {
        menu.exec(globalPos);
    }
}

void MainWindow::queueMoveAction()
{
    m_pendingAction = PendingAction::Move;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
}

void MainWindow::queueAttackAction()
{
    m_pendingAction = PendingAction::Attack;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
}

void MainWindow::queueGatherAction()
{
    m_pendingAction = PendingAction::Gather;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
}

void MainWindow::queueDigAction()
{
    m_pendingAction = PendingAction::Dig;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
}

void MainWindow::queueBuildMainHallAction()
{
    m_pendingAction = PendingAction::BuildMainHall;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(3, 3, true);
    updateActionLabel();
}

void MainWindow::queueBuildWallAction()
{
    m_pendingAction = PendingAction::BuildWall;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(1, 1, true);
    updateActionLabel();
}

void MainWindow::queueBuildStorageAction()
{
    m_pendingAction = PendingAction::BuildStorage;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(2, 2, true);
    updateActionLabel();
}

void MainWindow::queueBuildBarracksAction()
{
    m_pendingAction = PendingAction::BuildBarracks;
    m_mapView->setTargetingMode(true);
    m_mapView->setPlacementPreviewSize(2, 2, true);
    updateActionLabel();
}

void MainWindow::produceWorker()
{
    issueProduceCommand(UnitType::Worker);
}

void MainWindow::produceWarrior()
{
    issueProduceCommand(UnitType::Warrior);
}

void MainWindow::cancelCommands()
{
    if (!m_state) {
        return;
    }
    for (quint64 id : m_selectedEntities) {
        if (!m_state->entities.contains(id)) {
            continue;
        }
        const EntityState &entity = m_state->entities[id];
        if (entity.currentCommandId < 0) {
            continue;
        }
        QJsonObject command = commandObject(QStringLiteral("cancel"));
        command.insert(QStringLiteral("command_id"), entity.currentCommandId);
        emit sendCommandRequested(command);
    }
}

void MainWindow::clearSelection()
{
    m_selectedEntities.clear();
    m_pendingAction = PendingAction::None;
    m_mapView->setSelectedEntities(m_selectedEntities);
    m_mapView->setTargetingMode(false);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
    refreshSelectionInfo();
}

void MainWindow::requestStartGame()
{
    appendLog(QStringLiteral("Start match requested. Countdown should begin shortly."));
    emit startGameRequested();
}

void MainWindow::zoomMapIn()
{
    m_autoFitPending = false;
    m_mapView->zoomIn();
}

void MainWindow::zoomMapOut()
{
    m_autoFitPending = false;
    m_mapView->zoomOut();
}

void MainWindow::fitMapToViewport()
{
    if (!m_mapScrollArea) {
        return;
    }
    m_autoFitPending = true;
    m_mapView->fitToViewSize(m_mapScrollArea->viewport()->size());
}

void MainWindow::refreshUiFromState()
{
    if (!m_state || m_localPlayerId < 0 || !m_state->players.contains(m_localPlayerId)) {
        m_playerInfoLabel->setText(QStringLiteral("Player: not registered"));
        m_resourcesLabel->setText(QStringLiteral("Resources: food 0, stone 0"));
        refreshSelectionInfo();
        return;
    }

    const PlayerState &player = m_state->players[m_localPlayerId];
    m_playerInfoLabel->setText(
        QStringLiteral("Player %1 (%2), room %3, status %4")
            .arg(player.id)
            .arg(player.name)
            .arg(m_roomId)
            .arg(playerStatusName(player.status)));
    m_resourcesLabel->setText(QStringLiteral("Resources: food %1, stone %2").arg(player.food).arg(player.stone));
    refreshSelectionInfo();
    refreshCommandPanel();
}

void MainWindow::refreshSelectionInfo()
{
    m_selectionList->clear();
    if (!m_state) {
        return;
    }

    for (quint64 id : m_selectedEntities) {
        if (!m_state->entities.contains(id)) {
            continue;
        }
        const EntityState &entity = m_state->entities[id];
        const QString typeName = entity.isUnit() ? unitTypeName(entity.unitType) : buildingTypeName(entity.buildingType);
        const QString detail = entity.isUnit() ? unitStateName(entity.unitState)
                                               : (entity.complete ? QStringLiteral("Complete") : QStringLiteral("Under construction"));
        m_selectionList->addItem(QStringLiteral("#%1 %2 @ (%3,%4) HP %5/%6 [%7]")
                                     .arg(entity.id)
                                     .arg(typeName)
                                     .arg(entity.x)
                                     .arg(entity.y)
                                     .arg(entity.health)
                                     .arg(entity.maxHealth)
                                     .arg(detail));
    }
    refreshCommandPanel();
}

void MainWindow::refreshCommandPanel()
{
    const bool hasUnits = !selectedUnits().isEmpty();
    const bool hasWarriors = !selectedWarriors().isEmpty();
    const bool hasWorkers = !selectedWorkers().isEmpty();
    const QVector<quint64> buildings = selectedBuildings();
    bool hasMainHall = false;
    bool hasBarracks = false;
    if (m_state) {
        for (quint64 id : buildings) {
            if (!m_state->entities.contains(id)) {
                continue;
            }
            const EntityState &entity = m_state->entities[id];
            hasMainHall = hasMainHall || entity.buildingType == BuildingType::MainHall;
            hasBarracks = hasBarracks || entity.buildingType == BuildingType::Barracks;
        }
    }

    bool canCancel = false;
    if (m_state) {
        for (quint64 id : m_selectedEntities) {
            if (m_state->entities.contains(id) && m_state->entities[id].currentCommandId >= 0) {
                canCancel = true;
                break;
            }
        }
    }

    m_startGameButton->setVisible(m_connected && !m_gameRunning);
    m_startGameButton->setEnabled(m_connected && !m_gameRunning && m_countdownSecondsRemaining == 0);
    m_moveButton->setVisible(hasUnits);
    m_attackButton->setVisible(hasWarriors);
    m_gatherButton->setVisible(hasWorkers);
    m_digButton->setVisible(hasWorkers);
    m_buildHallButton->setVisible(hasWorkers);
    m_buildWallButton->setVisible(hasWorkers);
    m_buildStorageButton->setVisible(hasWorkers);
    m_buildBarracksButton->setVisible(hasWorkers);
    m_produceWorkerButton->setVisible(hasMainHall);
    m_produceWarriorButton->setVisible(hasBarracks);
    m_cancelCommandButton->setVisible(canCancel);

    m_buildHallButton->setEnabled(canAfford(0, 100));
    m_buildWallButton->setEnabled(canAfford(0, 10));
    m_buildStorageButton->setEnabled(canAfford(50, 50));
    m_buildBarracksButton->setEnabled(canAfford(100, 100));
    m_produceWorkerButton->setEnabled(canAfford(50, 0));
    m_produceWarriorButton->setEnabled(canAfford(75, 25));

    const bool hasVisibleActions =
        m_startGameButton->isVisible() ||
        m_moveButton->isVisible() ||
        m_attackButton->isVisible() ||
        m_gatherButton->isVisible() ||
        m_digButton->isVisible() ||
        m_buildHallButton->isVisible() ||
        m_buildWallButton->isVisible() ||
        m_buildStorageButton->isVisible() ||
        m_buildBarracksButton->isVisible() ||
        m_produceWorkerButton->isVisible() ||
        m_produceWarriorButton->isVisible() ||
        m_cancelCommandButton->isVisible();

    if (!m_state || m_selectedEntities.isEmpty()) {
        if (!m_gameRunning) {
            m_commandHelpLabel->setText(QStringLiteral("Use Start Match to begin when all players are ready."));
        } else {
            m_commandHelpLabel->setText(QStringLiteral("Select units or buildings to see available actions."));
        }
    } else if (!hasVisibleActions) {
        m_commandHelpLabel->setText(QStringLiteral("No actions are currently available for this selection."));
    } else {
        m_commandHelpLabel->setText(QStringLiteral("Only actions relevant to the current selection are shown."));
    }
    m_commandHelpLabel->setVisible(true);
    m_commandContainer->adjustSize();
}

void MainWindow::updateActionLabel()
{
    m_actionLabel->setText(QStringLiteral("Action: %1").arg(pendingActionName(m_pendingAction)));
}

QVector<EntityState> MainWindow::selectedEntities() const
{
    QVector<EntityState> result;
    if (!m_state) {
        return result;
    }
    for (quint64 id : m_selectedEntities) {
        if (m_state->entities.contains(id)) {
            result.append(m_state->entities[id]);
        }
    }
    return result;
}

QVector<quint64> MainWindow::selectedUnits() const
{
    QVector<quint64> result;
    if (!m_state) {
        return result;
    }
    for (quint64 id : m_selectedEntities) {
        if (m_state->entities.contains(id) && m_state->entities[id].isUnit()) {
            result.append(id);
        }
    }
    return result;
}

QVector<quint64> MainWindow::selectedWarriors() const
{
    QVector<quint64> result;
    if (!m_state) {
        return result;
    }
    for (quint64 id : m_selectedEntities) {
        if (m_state->entities.contains(id) &&
            m_state->entities[id].isUnit() &&
            m_state->entities[id].unitType == UnitType::Warrior) {
            result.append(id);
        }
    }
    return result;
}

QVector<quint64> MainWindow::selectedWorkers() const
{
    QVector<quint64> result;
    if (!m_state) {
        return result;
    }
    for (quint64 id : m_selectedEntities) {
        if (m_state->entities.contains(id) &&
            m_state->entities[id].isUnit() &&
            m_state->entities[id].unitType == UnitType::Worker) {
            result.append(id);
        }
    }
    return result;
}

QVector<quint64> MainWindow::selectedBuildings() const
{
    QVector<quint64> result;
    if (!m_state) {
        return result;
    }
    for (quint64 id : m_selectedEntities) {
        if (m_state->entities.contains(id) && m_state->entities[id].isBuilding()) {
            result.append(id);
        }
    }
    return result;
}

EntityState MainWindow::entityAtCellForAttack(int x, int y) const
{
    if (!m_state) {
        return {};
    }
    const QVector<quint64> ids = m_state->entityIdsAt(x, y);
    for (quint64 id : ids) {
        if (!m_state->entities.contains(id)) {
            continue;
        }
        const EntityState &entity = m_state->entities[id];
        if (entity.ownerId != m_localPlayerId) {
            return entity;
        }
    }
    return {};
}

bool MainWindow::canAfford(int foodCost, int stoneCost) const
{
    if (!m_state || m_localPlayerId < 0 || !m_state->players.contains(m_localPlayerId)) {
        return false;
    }
    const PlayerState &player = m_state->players[m_localPlayerId];
    return player.food >= foodCost && player.stone >= stoneCost;
}

void MainWindow::executePendingAction(int x, int y)
{
    switch (m_pendingAction) {
    case PendingAction::Move:
        issueMoveCommand(x, y);
        break;
    case PendingAction::Attack: {
        const EntityState target = entityAtCellForAttack(x, y);
        if (target.id != 0) {
            issueAttackCommand(target.id);
        } else {
            appendLog(QStringLiteral("No enemy entity at target cell."));
        }
        break;
    }
    case PendingAction::Gather:
        issueGatherCommand(x, y);
        break;
    case PendingAction::Dig:
        issueDigCommand(x, y);
        break;
    case PendingAction::BuildMainHall:
        issueBuildCommand(BuildingType::MainHall, x, y);
        break;
    case PendingAction::BuildWall:
        issueBuildCommand(BuildingType::Wall, x, y);
        break;
    case PendingAction::BuildStorage:
        issueBuildCommand(BuildingType::Storage, x, y);
        break;
    case PendingAction::BuildBarracks:
        issueBuildCommand(BuildingType::Barracks, x, y);
        break;
    case PendingAction::None:
        break;
    }

    m_pendingAction = PendingAction::None;
    m_mapView->setTargetingMode(false);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    updateActionLabel();
}

void MainWindow::issueMoveCommand(int x, int y)
{
    for (quint64 unitId : selectedUnits()) {
        QJsonObject command = commandObject(QStringLiteral("move"));
        command.insert(QStringLiteral("unit_id"), static_cast<qint64>(unitId));
        command.insert(QStringLiteral("x"), x);
        command.insert(QStringLiteral("y"), y);
        emit sendCommandRequested(command);
    }
}

void MainWindow::issueAttackCommand(quint64 targetId)
{
    for (quint64 attackerId : selectedWarriors()) {
        QJsonObject command = commandObject(QStringLiteral("attack"));
        command.insert(QStringLiteral("attacker_id"), static_cast<qint64>(attackerId));
        command.insert(QStringLiteral("target_id"), static_cast<qint64>(targetId));
        emit sendCommandRequested(command);
    }
}

void MainWindow::issueGatherCommand(int x, int y)
{
    for (quint64 workerId : selectedWorkers()) {
        QJsonObject command = commandObject(QStringLiteral("gather"));
        command.insert(QStringLiteral("worker_id"), static_cast<qint64>(workerId));
        command.insert(QStringLiteral("x"), x);
        command.insert(QStringLiteral("y"), y);
        emit sendCommandRequested(command);
    }
}

void MainWindow::issueDigCommand(int x, int y)
{
    for (quint64 workerId : selectedWorkers()) {
        QJsonObject command = commandObject(QStringLiteral("dig"));
        command.insert(QStringLiteral("worker_id"), static_cast<qint64>(workerId));
        command.insert(QStringLiteral("x"), x);
        command.insert(QStringLiteral("y"), y);
        emit sendCommandRequested(command);
    }
}

void MainWindow::issueBuildCommand(BuildingType type, int x, int y)
{
    const QVector<quint64> workers = selectedWorkers();
    if (workers.isEmpty()) {
        appendLog(QStringLiteral("Select a worker to build."));
        return;
    }

    QJsonObject command = commandObject(QStringLiteral("build"));
    command.insert(QStringLiteral("builder_id"), static_cast<qint64>(workers.first()));
    command.insert(QStringLiteral("building_type"), static_cast<int>(type));
    command.insert(QStringLiteral("x"), x);
    command.insert(QStringLiteral("y"), y);
    emit sendCommandRequested(command);
}

void MainWindow::issueProduceCommand(UnitType type)
{
    const QVector<quint64> buildings = selectedBuildings();
    if (buildings.isEmpty()) {
        appendLog(QStringLiteral("Select a building to produce a unit."));
        return;
    }

    for (quint64 buildingId : buildings) {
        if (!m_state || !m_state->entities.contains(buildingId)) {
            continue;
        }
        const EntityState &building = m_state->entities[buildingId];
        if (type == UnitType::Worker && building.buildingType != BuildingType::MainHall) {
            continue;
        }
        if (type == UnitType::Warrior && building.buildingType != BuildingType::Barracks) {
            continue;
        }
        QJsonObject command = commandObject(QStringLiteral("produce"));
        command.insert(QStringLiteral("building_id"), static_cast<qint64>(buildingId));
        command.insert(QStringLiteral("unit_type"), static_cast<int>(type));
        emit sendCommandRequested(command);
    }
}

QJsonObject MainWindow::commandObject(const QString &command) const
{
    QJsonObject object;
    object.insert(QStringLiteral("command"), command);
    return object;
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (m_autoFitPending && m_state && m_state->hasMap()) {
        fitMapToViewport();
    }
}

void MainWindow::onCountdownStarted(int seconds)
{
    m_gameRunning = false;
    m_countdownSecondsRemaining = seconds;
    if (seconds > 0) {
        m_statusLabel->setText(QStringLiteral("Match starts in %1...").arg(seconds));
        m_countdownTimer.start();
        appendLog(QStringLiteral("Match countdown started: %1").arg(seconds));
    }
    refreshCommandPanel();
}

void MainWindow::onCountdownCancelled()
{
    m_gameRunning = false;
    m_countdownSecondsRemaining = 0;
    m_countdownTimer.stop();
    m_statusLabel->setText(QStringLiteral("Waiting for players"));
    appendLog(QStringLiteral("Match countdown cancelled."));
    refreshCommandPanel();
}

void MainWindow::onGameStarted()
{
    setConnected(true);
    m_gameRunning = true;
    m_countdownSecondsRemaining = 0;
    m_countdownTimer.stop();
    m_statusLabel->setText(QStringLiteral("Game running"));
    appendLog(QStringLiteral("Match started."));
    refreshCommandPanel();
}

void MainWindow::onGameFinished(const QString &message)
{
    Q_UNUSED(message);
    setConnected(true);
    m_gameRunning = false;
    m_countdownSecondsRemaining = 0;
    m_countdownTimer.stop();
    m_pendingAction = PendingAction::None;
    m_selectedEntities.clear();
    m_mapView->setSelectedEntities(m_selectedEntities);
    m_mapView->setTargetingMode(false);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    m_statusLabel->setText(QStringLiteral("Match finished"));
    updateActionLabel();
    refreshSelectionInfo();
    refreshCommandPanel();
}

void MainWindow::onWaitingForPlayers()
{
    if (m_localPlayerId >= 0) {
        setConnected(true);
    }
    m_gameRunning = false;
    m_countdownSecondsRemaining = 0;
    m_countdownTimer.stop();
    m_pendingAction = PendingAction::None;
    m_selectedEntities.clear();
    m_mapView->setSelectedEntities(m_selectedEntities);
    m_mapView->setTargetingMode(false);
    m_mapView->setPlacementPreviewSize(1, 1, false);
    m_statusLabel->setText(QStringLiteral("Waiting for players"));
    updateActionLabel();
    refreshSelectionInfo();
    refreshCommandPanel();
}

void MainWindow::onCountdownTick()
{
    if (m_countdownSecondsRemaining <= 0) {
        m_countdownTimer.stop();
        return;
    }

    --m_countdownSecondsRemaining;
    if (m_countdownSecondsRemaining > 0) {
        m_statusLabel->setText(QStringLiteral("Match starts in %1...").arg(m_countdownSecondsRemaining));
        appendLog(QStringLiteral("Countdown: %1").arg(m_countdownSecondsRemaining));
    } else {
        m_countdownTimer.stop();
        m_statusLabel->setText(QStringLiteral("Starting match..."));
        appendLog(QStringLiteral("Countdown finished. Starting match..."));
    }
    refreshCommandPanel();
}

}  // namespace strategium::client
