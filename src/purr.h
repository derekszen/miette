#pragma once

#include <QAudioSink>
#include <QIODevice>
#include <QTimer>
#include <atomic>

// A continuous mono source. A new stroke extends playback without looping a clip.
class Purr : public QIODevice {
    Q_OBJECT
public:
    Purr();
    ~Purr() override;
    void prepare();
    void play(bool enabled);
    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 8192 + QIODevice::bytesAvailable(); }

signals:
    void unavailable(bool failed);

private:
    qint64 readData(char *data, qint64 size) override;
    qint64 writeData(const char *, qint64) override { return -1; }
    QAudioSink *sink = nullptr;
    QTimer release{this};
    std::atomic_bool sounding = false;
    quint32 seed = 42;
    double breath = 0, phase = 0, air = 0, gain = 0;
};
