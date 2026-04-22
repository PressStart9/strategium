#pragma once

#include "client_state.h"

#include <QWidget>

namespace strategium::client {

class MinimapWidget : public QWidget {
    Q_OBJECT

public:
    explicit MinimapWidget(QWidget *parent = nullptr);

    void setGameState(const GameStatePtr &state);
    void setLocalPlayerId(int playerId);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    GameStatePtr m_state;
    int m_localPlayerId = -1;
};

}  // namespace strategium::client
