#pragma once

#include <QObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

class Media : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(bool working READ working NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QUrl preview READ preview NOTIFY changed)
    Q_PROPERTY(bool speaking READ speaking NOTIFY changed)
public:
    Media();
    ~Media() override;
    bool working() const { return stage != Idle; }
    bool recording() const { return stage == Record; }
    QString problem() const { return error; }
    Q_INVOKABLE QString image() const { return picture; }
    QUrl preview() const { return picture.isEmpty() ? QUrl{} : QUrl::fromLocalFile(picture); }
    bool speaking() const { return voice.state() != QProcess::NotRunning; }
    Q_INVOKABLE void region();
    Q_INVOKABLE void discard();
    Q_INVOKABLE void dictate();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void speak(const QString &text);
    Q_INVOKABLE void silence();
signals:
    void changed();
    void transcribed(QString text);
private:
    enum Stage { Idle, Select, Capture, Record, Transcribe };
    void run(Stage next, const QString &program, const QStringList &args);
    void complete(bool ok);
    QTemporaryDir temp;
    QString error, picture, pending;
    QProcess job, voice;
    QTimer timeout;
    Stage stage = Idle;
};
