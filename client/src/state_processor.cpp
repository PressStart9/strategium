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
        m_hasAuthoritativeState = true;
        emit stateUpdated(cloneState(m_state));
        return;
    }

    if (type == QStringLiteral("delta")) {
        const bool isFullSnapshot = object.value(QStringLiteral("is_full_snapshot")).toBool(false);
        const int deltaTick = object.value(QStringLiteral("tick")).toInt(m_state->tick);

        if (!m_hasAuthoritativeState && !isFullSnapshot) {
            emit infoMessage(QStringLiteral("Ignoring incremental delta before initial snapshot."));
            return;
        }

        if (!isFullSnapshot && deltaTick <= m_state->tick) {
            emit infoMessage(QStringLiteral("Ignoring stale delta for tick %1 (current tick %2).")
                                 .arg(deltaTick)
                                 .arg(m_state->tick));
            return;
        }

        m_state->applyDeltaJson(object);
        m_hasAuthoritativeState = true;
        emit stateUpdated(cloneState(m_state));
        return;
    }

    emit infoMessage(QStringLiteral("State processor ignored message type: %1").arg(type));
}

void StateProcessor::reset()
{
    m_state = GameStatePtr::create();
    m_hasAuthoritativeState = false;
    emit stateUpdated(cloneState(m_state));
}

}  // namespace strategium::client
