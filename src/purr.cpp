#include "purr.h"

#include <QMediaDevices>
#include <cmath>
#include <cstring>

namespace {
constexpr int rate = 48000;
constexpr double turn = 6.28318530718;
}

Purr::Purr() {
    open(ReadOnly | Unbuffered);
    release.setSingleShot(true);
    connect(&release, &QTimer::timeout, this, [this] { sink->stop(); });
}

Purr::~Purr() {
    if (sink)
        sink->stop();
}

void Purr::prepare() {
    QMediaDevices::defaultAudioOutput();
}

void Purr::play(bool enabled) {
    sounding = enabled;
    if (!enabled) {
        if (sink)
            release.start(250); // Let the last samples fade before releasing the device.
        return;
    }
    release.stop();
    if (sink && sink->state() == QtAudio::ActiveState)
        return;
    delete sink;
    sink = nullptr;
    const auto device = QMediaDevices::defaultAudioOutput();
    QAudioFormat format;
    format.setSampleRate(rate);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    if (device.isNull() || !device.isFormatSupported(format)) {
        emit unavailable(true);
        return;
    }
    sink = new QAudioSink(device, format, this);
    sink->setBufferSize(4800);
    sink->start(this);
    emit unavailable(sink->error() != QtAudio::NoError);
}

qint64 Purr::readData(char *data, qint64 size) {
    const double target = sounding ? 1 : 0;
    const qint64 bytes = size - size % 2;
    for (qint64 i = 0; i < bytes; i += 2) {
        // A pulsed, breathy rumble. The pitch rises slightly on the inhale.
        const double inhale = std::sin(breath);
        breath = std::fmod(breath + turn * .46 / rate, turn);
        phase = std::fmod(phase + turn * (25.8 + 1.4 * inhale) / rate, turn);
        seed = 1664525u * seed + 1013904223u;
        air += .065 * (seed / 2147483648.0 - 1 - air);
        gain += (target - gain) * .00065;
        const double pulse = .55 + .45 * std::cos(phase);
        const double tone = std::sin(4 * phase) + .5 * std::sin(6 * phase) + 1.75 * air;
        const qint16 sample = qint16(4100 * gain * (.38 + .62 * std::abs(inhale)) * pulse * tone);
        std::memcpy(data + i, &sample, sizeof sample);
    }
    return bytes;
}
