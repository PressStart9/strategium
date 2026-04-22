#include "state_processor.h"

#include <QJsonDocument>

namespace strategium::client {

namespace {

GameStatePtr cloneState(const GameStatePtr &state)
{
    return GameStatePtr::create(*state);
}

}  // namespace

StateProcessor::StateProcessor(QObject *parent)
    : QObject(parent)
    , m_state(GameStatePtr::create())
{
}

void StateProcessor::processMessage(const QByteArray &message)
{
    QJsonParseError parseError{};
    const QJsonDocument document = QJsonDocument::fromJson(message, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject()) {
        emit errorOccurred(QStringLiteral("State processor received invalid JSON."));
        return;
    }

    const QJsonObject object = document.object();
    const QString type = object.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("game_state")) {
        m_state->applyGameStateJson(object);
        emit stateUpdated(cloneState(m_state));
        return;
    }

    if (type == QStringLiteral("delta")) {
        m_state->applyDeltaJson(object);
        emit stateUpdated(cloneState(m_state));
        return;
    }

    emit infoMessage(QStringLiteral("State processor ignored message type: %1").arg(type));
}

void StateProcessor::reset()
{
    m_state = GameStatePtr::create();
    emit stateUpdated(cloneState(m_state));
}

}  // namespace strategium::client
