#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QPointF>
#include <QTimer>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool purring READ purring NOTIFY moodChanged)
    Q_PROPERTY(bool winking READ winking NOTIFY moodChanged)
    Q_PROPERTY(bool hopping READ hopping NOTIFY moodChanged)
    Q_PROPERTY(bool muted READ muted NOTIFY mutedChanged)
    Q_PROPERTY(bool audioError READ audioError NOTIFY audioErrorChanged)

public:
    Backend();
    bool purring() const { return mood == Purr; }
    bool winking() const { return mood == Wink; }
    bool hopping() const { return mood == Hop; }
    bool muted() const { return silent; }
    bool audioError() const { return failed; }
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void tap(qreal y);
    Q_INVOKABLE void stroke(QPointF point);
    Q_INVOKABLE void leaveHead();
    void setAudioError(bool error);

signals:
    void moodChanged();
    void mutedChanged();
    void audioErrorChanged();
    void soundRequested(bool play);

private:
    enum Mood { Idle, Purr, Wink, Hop };
    void react(Mood next, int duration);
    Mood mood = Idle;
    bool silent = false;
    bool failed = false;
    QTimer settle;
    QElapsedTimer motion;
    QPointF last;
    qreal travel = 0;
};
