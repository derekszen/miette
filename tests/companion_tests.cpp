#include <QtTest>
#include "companion.h"
#include "media.h"

namespace {
QString stub(QTemporaryDir &dir, const QString &reply, bool slow = false) {
    const auto path = dir.filePath("pi");
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) return {};
    f.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > args\ncat > request\n");
    if (slow) f.write("exec sleep 10\n");
    const QJsonObject message{{"role", "assistant"}, {"provider", "ai-router"}, {"model", "codex-max"},
                              {"stopReason", "stop"}, {"content", QJsonArray{QJsonObject{{"type", "thinking"}, {"thinking", "private"}},
                                                                         QJsonObject{{"type", "text"}, {"text", reply}}}}};
    f.write("printf '%s\\n' '{\"type\":\"message_update\",\"assistantMessageEvent\":{\"type\":\"text_delta\",\"delta\":\"hello\"}}'\n");
    f.write("printf '%s\\n' '" + QJsonDocument(QJsonObject{{"type", "message_end"}, {"message", message}}).toJson(QJsonDocument::Compact) + "'\n");
    f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return path;
}
QByteArray contents(QString path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray{};
}
}

class CompanionTests : public QObject {
    Q_OBJECT
private slots:
    void initTestCase() {
        qunsetenv("MIETTE_MODEL");
        qunsetenv("MIETTE_PROVIDER");
    }
    void conversation() {
        QTemporaryDir dir;
        auto pi = stub(dir, "[curious] Tell me more!");
        Companion chat(dir.path(), pi);
        chat.remember("I love tea");
        QSignalSpy replies(&chat, &Companion::replied);
        QVERIFY(chat.send("@/private-file"));
        QVERIFY(!chat.send("concurrent"));
        QTRY_COMPARE(replies.count(), 1);
        QCOMPARE(replies.first().first(), "curious");
        QCOMPARE(replies.first().last(), "Tell me more!");
        const auto args = contents(dir.filePath("args"));
        QVERIFY(!args.contains("private-file"));
        QVERIFY(args.contains("--no-tools\n") && args.contains("--no-mcp\n") && args.contains("--no-session\n"));
        QVERIFY(contents(dir.filePath("request")).contains("private-file"));
        const auto file = dir.filePath("conversation.json");
        QVERIFY(!(QFile::permissions(file) & (QFile::ReadGroup | QFile::ReadOther)));
        Companion next(dir.path(), pi);
        QCOMPARE(next.messages().size(), 2);
        QCOMPARE(next.memory(), "I love tea");
        QVERIFY(next.send("Again"));
        QTRY_VERIFY(!next.busy());
        QVERIFY(contents(dir.filePath("request")).contains("Tell me more!"));
        next.clear();
        QVERIFY(!QFile::exists(file));
        QVERIFY(next.messages().isEmpty() && next.memory().isEmpty());
    }
    void proposals() {
        QTemporaryDir dir;
        Companion chat(dir.path(), stub(dir, "[happy|timer:5] Confirm?"));
        chat.send("timer please");
        QTRY_VERIFY(!chat.busy());
        QVERIFY(!chat.proposal().isEmpty());
        chat.decide(true);
        QVERIFY(chat.proposal().isEmpty());
        QCOMPARE(chat.messages().last().toMap()["text"], "Timer started.");
        QSignalSpy consumed(&chat, &Companion::attachmentConsumed);
        chat.send("Look", dir.filePath("sample.png"));
        QTRY_COMPARE(consumed.count(), 1);
        QVERIFY(chat.proposal().isEmpty());
        chat.checkIn();
        QVERIFY(!chat.busy());
        chat.setProactive(true);
        chat.checkIn();
        QVERIFY(chat.busy());
        QTRY_VERIFY(!chat.busy());
        QVERIFY(chat.proposal().isEmpty());
        stub(dir, "[happy|shell] Unexpected");
        chat.send("test");
        QTRY_VERIFY(!chat.busy());
        QVERIFY(chat.proposal().isEmpty());
    }
    void cancellation() {
        QTemporaryDir dir;
        Companion chat(dir.path(), stub(dir, "[happy] late", true));
        chat.send("hi");
        QTRY_VERIFY(QFile::exists(dir.filePath("request")));
        chat.cancel();
        QVERIFY(!chat.busy());
        stub(dir, "[happy] fresh");
        chat.send("retry");
        QTRY_VERIFY(!chat.busy());
        QCOMPARE(chat.messages().last().toMap()["text"], "fresh");
    }
    void mediaUsesExplicitInput() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto install = [&](const QString &name, const QByteArray &body) {
            QFile f(dir.filePath(name));
            QVERIFY(f.open(QIODevice::WriteOnly));
            f.write("#!/bin/sh\n" + body + "\n");
            QVERIFY(f.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        };
        install("slurp", "echo '0,0 20x20'");
        install("grim", "cp \"$(dirname \"$0\")/sample.png\" \"$5\"");
        install("ffmpeg", "read -r line || true");
        install("voxtype", "printf 'Loading audio file: fake.wav\\nProcessing test samples...\\n\\nHello there.\\n'");
        install("espeak-ng", "cat > \"$(dirname \"$0\")/speech\"");
        QImage sample(20, 20, QImage::Format_RGB32);
        sample.fill(Qt::green);
        QVERIFY(sample.save(dir.filePath("sample.png")));
        const auto path = qgetenv("PATH");
        auto restore = qScopeGuard([&] { qputenv("PATH", path); });
        qputenv("PATH", dir.path().toUtf8() + ":" + path);
        Media media;
        QVERIFY(!media.recording() && media.image().isEmpty());
        media.region();
        QTRY_VERIFY(!media.working());
        const auto image = media.image();
        QVERIFY(QFile::exists(image));
        media.discard();
        QVERIFY(!QFile::exists(image));
        QSignalSpy text(&media, &Media::transcribed);
        media.dictate();
        QVERIFY(media.recording());
        media.dictate();
        QTRY_COMPARE(text.size(), 1);
        QCOMPARE(text.first().first(), "Hello there.");
        media.speak("$(echo literal)");
        QTRY_VERIFY(!media.speaking());
        QCOMPARE(contents(dir.filePath("speech")), "$(echo literal)");
    }
    void live() {
        // Opt-in only. No desktop capture, microphone or personal history.
        if (!qEnvironmentVariableIsSet("MIETTE_LIVE_TEST")) QSKIP("Set MIETTE_LIVE_TEST to contact the model.");
        QTemporaryDir dir;
        Companion chat(dir.path());
        QSignalSpy replies(&chat, &Companion::replied);
        chat.remember("The test nickname is Juniper.");
        chat.send("Greet me by my test nickname. My favorite fruit is kiwi.");
        QTRY_VERIFY_WITH_TIMEOUT(!chat.busy(), 125000);
        QVERIFY2(chat.error().isEmpty(), qPrintable(chat.error()));
        QVERIFY(replies.last().last().toString().contains("Juniper", Qt::CaseInsensitive));
        QImage image(200, 200, QImage::Format_RGB32);
        image.fill(Qt::red);
        const auto path = dir.filePath("sample.png");
        QVERIFY(image.save(path));
        chat.send("Name the solid color of this picture and my favorite fruit, in English.", path);
        QTRY_VERIFY_WITH_TIMEOUT(!chat.busy(), 125000);
        QVERIFY2(chat.error().isEmpty(), qPrintable(chat.error()));
        const auto answer = replies.last().last().toString().toLower();
        QVERIFY2(answer.contains("red") && answer.contains("kiwi"), qPrintable(answer));
        chat.send("Please start a 10 minute timer.");
        QTRY_VERIFY_WITH_TIMEOUT(!chat.busy(), 125000);
        QVERIFY2(chat.proposal().contains("10"), qPrintable(chat.error()));
        chat.decide(false);
    }
};
QTEST_GUILESS_MAIN(CompanionTests)
#include "companion_tests.moc"
