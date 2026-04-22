#pragma once

#include "client_state.h"

#include <QObject>

namespace strategium::client {

class StateProcessor : public QObject {
    Q_OBJECT

public:
    explicit StateProcessor(QObject *parent = nullptr);

public slots:
    void processMessage(const QByteArray &message);
    void reset();

signals:
    void stateUpdated(const GameStatePtr &state);
    void infoMessage(const QString &message);
    void errorOccurred(const QString &message);

private:
    GameStatePtr m_state;
    bool m_hasAuthoritativeState = false;
};

}  // namespace strategium::client
