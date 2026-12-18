#pragma once

#include <QElapsedTimer>
#include <QJsonArray>
#include <QProcess>
#include <QTimer>
#include <QVariantList>

// Pi runs without tools. Only a confirmed, locally validated proposal can
// change the desktop. Model output is never a program, path or command line.
class Companion : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList messages READ messages NOTIFY changed)
    Q_PROPERTY(QString draft READ draft NOTIFY draftChanged)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString proposal READ proposal NOTIFY changed)
    Q_PROPERTY(QString memory READ memory NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool proactive READ proactive WRITE setProactive NOTIFY changed)
    Q_PROPERTY(QString model READ model CONSTANT)
public:
    explicit Companion(QString directory, QString executable = "pi");
    ~Companion() override;
    QVariantList messages() const { return history.toVariantList(); }
    QString draft() const { return preview; }
    QString error() const { return problem; }
    QString proposal() const;
    QString memory() const { return note; }
    bool busy() const { return current != nullptr; }
    bool proactive() const { return automatic; }
    QString model() const { return modelId; }
    void setProactive(bool enabled);
    Q_INVOKABLE bool send(QString text, const QString &image = {});
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void clear();
    Q_INVOKABLE void decide(bool approve);
    Q_INVOKABLE void petted();
    Q_INVOKABLE void remember(QString text);
    Q_INVOKABLE void checkIn();
signals:
    void changed();
    void draftChanged();
    void replied(QString mood, QString text);
    void attachmentConsumed();
private:
    void ask(QString text, const QString &image, const QString &event);
    void consume();
    void finish(bool success);
    void append(const QString &role, const QString &text);
    void save();
    void fail(const QString &reason);
    QString storage, program, modelId, provider;
    QJsonArray history;
    QString note, preview, problem, action, finalText, eventName;
    QProcess *current = nullptr;
    QTimer timeout, idle, reminder;
    QElapsedTimer lastPat;
    bool automatic = false;
    bool hasImage = false;
};
