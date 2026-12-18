#include "backend.h"

#include <QLineF>

namespace {
constexpr int fringe = 148;
}

Backend::Backend() {
    settle.setSingleShot(true);
    connect(&settle, &QTimer::timeout, this, [this] { react(Idle, 0); });
}

void Backend::react(Mood next, int duration) {
    if (duration)
        settle.start(duration);
    if (mood == next)
        return;
    const bool wasPurring = purring();
    mood = next;
    emit moodChanged();
    if (!silent && purring() != wasPurring)
        emit soundRequested(purring());
}

void Backend::toggleMute() {
    silent = !silent;
    emit mutedChanged();
    if (purring())
        emit soundRequested(!silent);
}

void Backend::setAudioError(bool error) {
    if (failed != error) {
        failed = error;
        emit audioErrorChanged();
    }
}

void Backend::tap(qreal y) {
    if (y <= fringe)
        react(Purr, 1650);
    else if (y < 235)
        react(Wink, 720);
    else
        react(Hop, 530);
}

void Backend::leaveHead() {
    motion.invalidate();
    travel = 0;
}

void Backend::stroke(QPointF point) {
    // Use distance, not the number of mouse events, so slow and fast mice agree.
    if (point.y() > fringe || point.y() < 30 || point.x() < 34 || point.x() > 274) {
        leaveHead();
        return;
    }
    if (!motion.isValid() || motion.elapsed() > 380) {
        travel = 0;
    } else {
        travel += QLineF(last, point).length();
        if (travel >= (purring() ? 12 : 58)) {
            react(Purr, 1650);
            travel = 0;
        }
    }
    motion.start();
    last = point;
}
