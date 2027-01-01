#pragma once

// RunnerGame: the offline runner easter egg. Physics run here at ~60 FPS;
// RunnerGameModal.qml draws the sprites.

#include "util/singleton.hpp"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>
#include <array>

namespace atlas {

class RunnerGame : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    ATLAS_SINGLETON(RunnerGame)

    Q_PROPERTY(int state READ state NOTIFY stateChanged)
    Q_PROPERTY(int score READ score NOTIFY scoreChanged)
    Q_PROPERTY(int highScore READ highScore NOTIFY highScoreChanged)
    Q_PROPERTY(double playerX READ playerX NOTIFY playerMoved)
    Q_PROPERTY(double playerY READ playerY NOTIFY playerMoved)
    Q_PROPERTY(bool isDucking READ isDucking NOTIFY playerMoved)
    Q_PROPERTY(bool isJumping READ isJumping NOTIFY playerMoved)
    Q_PROPERTY(int playerFrame READ playerFrame NOTIFY playerMoved)
    Q_PROPERTY(double introProgress READ introProgress NOTIFY introProgressChanged)
    Q_PROPERTY(QVariantList groundSegments READ groundSegments NOTIFY groundMoved)
    Q_PROPERTY(QVariantList obstacles READ obstacles NOTIFY obstaclesChanged)
    Q_PROPERTY(QVariantList clouds READ clouds NOTIFY cloudsChanged)
    Q_PROPERTY(QVariantList stars READ stars NOTIFY starsChanged)
    Q_PROPERTY(bool isNightMode READ isNightMode NOTIFY nightModeChanged)
    Q_PROPERTY(double currentSpeed READ currentSpeed NOTIFY speedChanged)

public:
    enum GameState { Waiting, Running, Crashed };
    Q_ENUM(GameState)
    enum ObstacleType { CactusSmall, CactusLarge, Pterodactyl };
    Q_ENUM(ObstacleType)

    [[nodiscard]] int state() const { return m_state; }
    [[nodiscard]] int score() const { return m_score; }
    [[nodiscard]] int highScore() const { return m_highScore; }
    [[nodiscard]] double playerX() const { return m_playerX; }
    [[nodiscard]] double playerY() const { return m_playerY; }
    [[nodiscard]] bool isDucking() const { return m_isDucking; }
    [[nodiscard]] bool isJumping() const { return m_isJumping; }
    [[nodiscard]] int playerFrame() const { return m_playerFrame; }
    [[nodiscard]] double introProgress() const { return m_introProgress; }
    [[nodiscard]] QVariantList groundSegments() const;
    [[nodiscard]] QVariantList obstacles() const;
    [[nodiscard]] QVariantList clouds() const;
    [[nodiscard]] QVariantList stars() const;
    [[nodiscard]] bool isNightMode() const { return m_isNightMode; }
    [[nodiscard]] double currentSpeed() const { return m_speed; }

    Q_INVOKABLE void start();
    Q_INVOKABLE void jump();
    Q_INVOKABLE void endJump();
    Q_INVOKABLE void setDucking(bool ducking);
    Q_INVOKABLE void restart();
    Q_INVOKABLE void reset();
    Q_INVOKABLE void pause();

Q_SIGNALS:
    void stateChanged();
    void scoreChanged();
    void highScoreChanged();
    void playerMoved();
    void groundMoved();
    void introProgressChanged();
    void obstaclesChanged();
    void cloudsChanged();
    void starsChanged();
    void nightModeChanged();
    void speedChanged();
    void jumpSoundTriggered();
    void scoreSoundTriggered();
    void hitSoundTriggered();
    void frameUpdated();

private:
    struct Obstacle {
        int kind = 0;
        double x = 0;
        double y = 0;
        double width = 0;
        double height = 0;
        int size = 1;
        int frame = 0;
        double frameTimer = 0;
        double speedOffset = 0;
    };
    struct Segment {
        double x;
        int sourceX;
    };
    struct Cloud {
        double x;
        double y;
        double speed;
    };

    RunnerGame();
    void beginRunning(bool intro);
    void launchJump();
    void gameLoop();
    void updateGround(double frames);
    void updatePhysics(double frames, double dt);
    bool updateObstacles(double frames, double dt);
    void spawnObstacle();
    void updateClouds(double frames);
    [[nodiscard]] bool collides(const Obstacle& o) const;
    void crash();

    QTimer m_timer;
    QElapsedTimer m_clock;
    int m_state = Waiting;
    int m_score = 0;
    int m_highScore = 0;
    double m_distanceRan = 0;
    int m_lastScoreSound = 0;
    bool m_playingIntro = false;
    double m_introProgress = 0;
    double m_runningTime = 0;
    double m_playerX = 50;
    double m_playerY = 0;
    double m_jumpVelocity = 0;
    bool m_isJumping = false;
    bool m_isDucking = false;
    bool m_speedDrop = false;
    bool m_reachedMinHeight = false;
    bool m_jumpPendingEnd = false;
    int m_playerFrame = 0;
    double m_legTimer = 0;
    double m_blinkTimer = 0;
    double m_blinkDelay = 3;
    double m_speed = 0;
    double m_obstacleSpawnTimer = 0;
    double m_minObstacleGap = 120;
    bool m_isNightMode = false;
    std::array<Segment, 2> m_ground;
    QList<Obstacle> m_obstacles;
    QList<Cloud> m_clouds;
    QList<QPointF> m_stars;
};

} // namespace atlas
