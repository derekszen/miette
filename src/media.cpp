#include "media.h"

#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QRegularExpression>
#include <QUuid>

Media::Media() {
    for (auto *child : {&job, &voice})
        child->setStandardErrorFile(QProcess::nullDevice());
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this, &Media::cancel);
    connect(&voice, &QProcess::stateChanged, this, &Media::changed);
    connect(&voice, &QProcess::errorOccurred, this, [this](QProcess::ProcessError reason) {
        if (reason == QProcess::FailedToStart) {
            error = tr("Speech requires espeak-ng.");
            emit changed();
        }
    });
    connect(&job, &QProcess::errorOccurred, this, [this](QProcess::ProcessError reason) {
        if (reason == QProcess::FailedToStart)
            complete(false);
    });
    connect(&job, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        complete(code == 0 && status == QProcess::NormalExit);
    });
}

Media::~Media() {
    job.disconnect(this);
    voice.disconnect(this);
    job.kill();
    voice.kill();
}

void Media::run(Stage next, const QString &program, const QStringList &args) {
    if (!temp.isValid()) {
        error = tr("Cannot create private temporary files.");
        emit changed();
        return;
    }
    error.clear();
    stage = next;
    timeout.start(60000);
    job.start(program, args);
    emit changed();
}

void Media::cancel() {
    stage = Idle;
    timeout.stop();
    job.kill();
    silence();
    emit changed();
}

void Media::region() {
    if (job.state() == QProcess::NotRunning && picture.isEmpty())
        run(Select, "slurp", {});
}

void Media::discard() {
    if (!picture.isEmpty())
        QFile::remove(picture);
    picture.clear();
    emit changed();
}

void Media::dictate() {
    if (recording()) {
        job.write("q");
        job.closeWriteChannel();
    } else if (job.state() == QProcess::NotRunning) {
        silence();
        run(Record, "ffmpeg", {"-loglevel", "error", "-y", "-f", "pulse", "-i", "default", "-t", "45",
                                "-ar", "16000", "-ac", "1", temp.filePath("voice.wav")});
    }
}

void Media::complete(bool ok) {
    timeout.stop();
    const auto output = QString::fromUtf8(job.readAllStandardOutput()).trimmed();
    const auto done = std::exchange(stage, Idle);
    const auto wav = temp.filePath("voice.wav");
    if (done == Select && ok && QRegularExpression("^-?\\d+,-?\\d+ \\d+x\\d+$").match(output).hasMatch()) {
        pending = temp.filePath(QUuid::createUuid().toString(QUuid::Id128) + ".png");
        run(Capture, "grim", {"-g", output, "-s", "1", pending});
        return;
    }
    if (done == Capture && ok && QImageReader(pending).canRead() && QFileInfo(pending).size() <= 8000000) {
        picture = pending;
    } else if (done == Capture || done == Select) {
        error = tr("Selection cancelled or unavailable. Use slurp and grim, under 8 MB.");
    } else if (done == Record && ok) {
        run(Transcribe, "voxtype", {"-q", "transcribe", wav});
        return;
    } else if (done == Transcribe && ok && !output.isEmpty()) {
        const int separator = output.indexOf("\n\n");
        const auto text = separator < 0 ? output : output.mid(separator + 2).trimmed();
        if (!text.startsWith("Loading audio file:"))
            emit transcribed(text);
        else
            error = tr("No speech detected.");
    } else if (done != Idle) {
        error = tr("Check microphone, FFmpeg and Voxtype setup.");
    }
    QFile::remove(wav);
    if (!pending.isEmpty() && pending != picture)
        QFile::remove(pending);
    pending.clear();
    emit changed();
}

void Media::speak(const QString &text) {
    if (speaking() || working() || text.isEmpty())
        return;
    error.clear();
    voice.start("espeak-ng", {"-v", "en+f3", "-s", "168", "--stdin"});
    voice.write(text.left(4000).toUtf8());
    voice.closeWriteChannel();
}

void Media::silence() {
    if (speaking())
        voice.kill();
}
