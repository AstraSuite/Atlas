#include "runnergame.hpp"

#include "util/settings.hpp"

#include <QRandomGenerator>
#include <QRectF>

namespace atlas {

namespace {

constexpr double kGroundY = 93.0;
constexpr double kGravity = 0.6;
constexpr double kInitialJumpVelocity = -10.0;
constexpr double kDropVelocity = -5.0;
constexpr double kSpeedDropCoefficient = 3.0;
constexpr double kInitialSpeed = 6.0;
constexpr double kMaxSpeed = 13.0;
constexpr double kAcceleration = 0.001;
constexpr double kVirtualWidth = 600.0;
// Seconds before obstacles spawn.
constexpr double kClearTime = 2.0;

int randomInt(int lo, int hi) {
    return QRandomGenerator::global()->bounded(lo, hi);
}

} // namespace

RunnerGame::RunnerGame()
    : m_highScore(settings::value(QStringLiteral("runner/highScore"), 0).toInt())
    , m_playerY(kGroundY)
    , m_speed(kInitialSpeed)
    , m_ground { { { 0.0, 2 }, { 600.0, 1202 } } }
    , m_clouds { { 120, 35, 0.4 }, { 320, 50, 0.35 }, { 500, 30, 0.5 } }
    , m_stars { { 80, 25 }, { 210, 45 }, { 360, 20 }, { 460, 55 }, { 540, 35 } } {
    m_timer.setInterval(16);
    m_timer.setTimerType(Qt::PreciseTimer);
    connect(&m_timer, &QTimer::timeout, this, &RunnerGame::gameLoop);
}

QVariantList RunnerGame::groundSegments() const {
    QVariantList list;
    for (const Segment& s : m_ground)
        list.append(QVariantMap { { QStringLiteral("x"), s.x }, { QStringLiteral("sourceX"), s.sourceX } });
    return list;
}

QVariantList RunnerGame::obstacles() const {
    QVariantList list;
    for (const Obstacle& o : m_obstacles) {
        list.append(QVariantMap { { QStringLiteral("type"), o.kind }, { QStringLiteral("x"), o.x }, { QStringLiteral("y"), o.y },
            { QStringLiteral("width"), o.width }, { QStringLiteral("height"), o.height }, { QStringLiteral("size"), o.size },
            { QStringLiteral("frame"), o.frame } });
    }
    return list;
}

QVariantList RunnerGame::clouds() const {
    QVariantList list;
    for (const Cloud& c : m_clouds)
        list.append(QVariantMap { { QStringLiteral("x"), c.x }, { QStringLiteral("y"), c.y } });
    return list;
}

QVariantList RunnerGame::stars() const {
    QVariantList list;
    for (const QPointF& s : m_stars)
        list.append(QVariantMap { { QStringLiteral("x"), s.x() }, { QStringLiteral("y"), s.y() } });
    return list;
}

void RunnerGame::beginRunning(bool intro) {
    m_state = Running;
    m_playingIntro = intro;
    m_introProgress = intro ? 0.0 : 1.0;
    m_clock.start();
    m_timer.start();
    Q_EMIT stateChanged();
    Q_EMIT introProgressChanged();
}

void RunnerGame::start() {
    if (m_state == Running)
        return;
    if (m_state == Crashed)
        reset();
    beginRunning(true);
}

void RunnerGame::restart() {
    reset();
    beginRunning(false);
}

void RunnerGame::reset() {
    m_timer.stop();
    m_state = Waiting;
    m_score = 0;
    m_distanceRan = 0;
    m_runningTime = 0;
    m_lastScoreSound = 0;
    m_playerX = 50;
    m_playerY = kGroundY;
    m_jumpVelocity = 0;
    m_isJumping = false;
    m_isDucking = false;
    m_speedDrop = false;
    m_reachedMinHeight = false;
    m_jumpPendingEnd = false;
    m_playerFrame = 0;
    m_legTimer = 0;
    m_blinkTimer = 0;
    m_speed = kInitialSpeed;
    m_obstacleSpawnTimer = 0;
    m_isNightMode = false;
    m_playingIntro = false;
    m_introProgress = 0;
    m_obstacles.clear();
    m_ground = { { { 0.0, 2 }, { 600.0, 1202 } } };
    Q_EMIT stateChanged();
    Q_EMIT scoreChanged();
    Q_EMIT playerMoved();
    Q_EMIT obstaclesChanged();
    Q_EMIT groundMoved();
    Q_EMIT introProgressChanged();
    Q_EMIT nightModeChanged();
    Q_EMIT frameUpdated();
}

void RunnerGame::pause() {
    if (m_state != Running)
        return;
    m_timer.stop();
    m_state = Waiting;
    Q_EMIT stateChanged();
}

void RunnerGame::launchJump() {
    m_jumpVelocity = kInitialJumpVelocity - m_speed / 10.0;
    m_isJumping = true;
    m_reachedMinHeight = false;
    m_jumpPendingEnd = false;
    m_speedDrop = false;
    Q_EMIT jumpSoundTriggered();
    Q_EMIT playerMoved();
}

void RunnerGame::jump() {
    switch (m_state) {
    case Waiting:
        start();
        launchJump();
        break;
    case Crashed:
        restart();
        launchJump();
        break;
    default:
        if (!m_isJumping)
            launchJump();
        break;
    }
}

void RunnerGame::endJump() {
    m_jumpPendingEnd = true;
    if (m_reachedMinHeight && m_jumpVelocity < kDropVelocity)
        m_jumpVelocity = kDropVelocity;
}

void RunnerGame::setDucking(bool ducking) {
    if (m_isDucking == ducking)
        return;
    m_isDucking = ducking;
    if (m_isJumping && ducking)
        m_speedDrop = true;
    Q_EMIT playerMoved();
}

void RunnerGame::gameLoop() {
    qint64 elapsedMs = m_clock.restart();
    if (elapsedMs > 100)
        elapsedMs = 16;
    const double dt = static_cast<double>(elapsedMs) / 1000.0;
    if (dt <= 0)
        return;
    const double frames = dt * 60.0;

    if (m_state == Running) {
        m_runningTime += dt;
        if (m_playingIntro) {
            m_introProgress = qMin(1.0, m_introProgress + dt / 0.4);
            if (m_introProgress >= 1.0)
                m_playingIntro = false;
            Q_EMIT introProgressChanged();
        }
        if (m_speed < kMaxSpeed)
            m_speed += kAcceleration * frames;
        m_distanceRan += m_speed * frames * 0.025;
        const int newScore = static_cast<int>(m_distanceRan);
        if (newScore != m_score) {
            m_score = newScore;
            Q_EMIT scoreChanged();
            if (newScore > 0 && newScore % 100 == 0 && newScore != m_lastScoreSound) {
                m_lastScoreSound = newScore;
                Q_EMIT scoreSoundTriggered();
            }
            // Invert every 700 points.
            const bool night = (newScore / 700) % 2 == 1;
            if (night != m_isNightMode) {
                m_isNightMode = night;
                Q_EMIT nightModeChanged();
            }
        }
        if (!m_playingIntro || m_introProgress > 0.4)
            updateGround(frames);
        updatePhysics(frames, dt);
        if (!updateObstacles(frames, dt))
            return;
        updateClouds(frames);
    } else if (m_state == Waiting) {
        // Idle blinking.
        m_blinkTimer += dt;
        if (m_blinkTimer >= m_blinkDelay) {
            m_playerFrame = 1;
            if (m_blinkTimer >= m_blinkDelay + 0.18) {
                m_playerFrame = 0;
                m_blinkTimer = 0;
                m_blinkDelay = randomInt(2000, 6000) / 1000.0;
            }
            Q_EMIT playerMoved();
        }
    }
    Q_EMIT frameUpdated();
}

void RunnerGame::updateGround(double frames) {
    const double distance = m_speed * frames;
    for (Segment& s : m_ground)
        s.x -= distance;
    for (int i = 0; i < 2; ++i) {
        if (m_ground[i].x <= -600.0) {
            m_ground[i].x = m_ground[1 - i].x + 600.0;
            m_ground[i].sourceX = QRandomGenerator::global()->bounded(2) ? 2 : 1202;
        }
    }
    Q_EMIT groundMoved();
}

void RunnerGame::updatePhysics(double frames, double dt) {
    if (m_isJumping) {
        const double coefficient = m_speedDrop ? kSpeedDropCoefficient : 1.0;
        m_playerY += m_jumpVelocity * coefficient * frames;
        m_jumpVelocity += kGravity * frames;
        if (m_playerY <= kGroundY - 30.0 || m_speedDrop) {
            m_reachedMinHeight = true;
            if (m_jumpPendingEnd && m_jumpVelocity < kDropVelocity)
                m_jumpVelocity = kDropVelocity;
        }
        if (m_playerY >= kGroundY) {
            m_playerY = kGroundY;
            m_jumpVelocity = 0;
            m_isJumping = false;
            m_speedDrop = false;
            m_reachedMinHeight = false;
            m_jumpPendingEnd = false;
        }
        m_playerFrame = 0;
    } else if (m_isDucking) {
        m_legTimer += dt;
        if (m_legTimer >= 1.0 / 8.0) {
            m_legTimer = 0;
            m_playerFrame = m_playerFrame == 3 ? 4 : 3;
        }
    } else {
        m_legTimer += dt;
        if (m_legTimer >= 1.0 / 12.0) {
            m_legTimer = 0;
            m_playerFrame = m_playerFrame == 0 ? 1 : 0;
        }
    }
    Q_EMIT playerMoved();
}

bool RunnerGame::collides(const Obstacle& o) const {
    const double x = m_playerX;
    const double y = m_playerY;
    const QRectF obstacle(o.x + 4, o.y + 4, o.width - 8, o.height - 8);
    if (m_isDucking && m_state != Crashed)
        return QRectF(x + 1, y + 18, 55, 25).intersects(obstacle);
    return QRectF(x + 22, y, 17, 16).intersects(obstacle) || QRectF(x + 1, y + 18, 30, 15).intersects(obstacle)
        || QRectF(x + 10, y + 35, 14, 12).intersects(obstacle);
}

// Returns false when the player crashed.
bool RunnerGame::updateObstacles(double frames, double dt) {
    if (m_runningTime < kClearTime)
        return true;
    for (qsizetype i = m_obstacles.size() - 1; i >= 0; --i) {
        Obstacle& o = m_obstacles[i];
        o.x -= (m_speed + o.speedOffset) * frames;
        if (o.kind == Pterodactyl) {
            o.frameTimer += dt;
            if (o.frameTimer >= 1.0 / 6.0) {
                o.frameTimer = 0;
                o.frame = o.frame == 0 ? 1 : 0;
            }
        }
        if (collides(o)) {
            crash();
            return false;
        }
        if (o.x + o.width < -40.0)
            m_obstacles.removeAt(i);
    }
    m_obstacleSpawnTimer += m_speed * frames;
    if (m_obstacleSpawnTimer >= m_minObstacleGap) {
        const bool room = m_obstacles.isEmpty() || kVirtualWidth - m_obstacles.last().x >= m_minObstacleGap;
        if (room) {
            spawnObstacle();
            m_obstacleSpawnTimer = 0;
            m_minObstacleGap = randomInt(110, 200) + m_speed * 12.0;
        }
    }
    Q_EMIT obstaclesChanged();
    return true;
}

void RunnerGame::spawnObstacle() {
    const int roll = randomInt(0, 100);
    Obstacle o;
    if (m_score > 350 && roll < 30) {
        static constexpr double heights[] = { 100.0, 75.0, 50.0 };
        o = { Pterodactyl, 0, heights[randomInt(0, 3)], 46, 40, 1, 0, 0, 0.8 };
    } else if (roll < 65) {
        const int count = randomInt(1, m_speed > 9.0 ? 4 : 3);
        o = { CactusSmall, 0, 105, 17.0 * count, 35, count, 0, 0, 0 };
    } else {
        const int count = randomInt(1, m_speed > 10.0 ? 4 : 3);
        o = { CactusLarge, 0, 90, 25.0 * count, 50, count, 0, 0, 0 };
    }
    o.x = kVirtualWidth + 20;
    m_obstacles.append(o);
}

void RunnerGame::updateClouds(double frames) {
    for (Cloud& c : m_clouds) {
        c.x -= c.speed * frames;
        if (c.x < -60) {
            c.x = kVirtualWidth + randomInt(30, 150);
            c.y = randomInt(15, 60);
        }
    }
    Q_EMIT cloudsChanged();
}

void RunnerGame::crash() {
    m_timer.stop();
    m_state = Crashed;
    m_playerFrame = 5;
    if (m_score > m_highScore) {
        m_highScore = m_score;
        settings::set(QStringLiteral("runner/highScore"), m_score);
        Q_EMIT highScoreChanged();
    }
    Q_EMIT hitSoundTriggered();
    Q_EMIT stateChanged();
    Q_EMIT playerMoved();
}

} // namespace atlas
