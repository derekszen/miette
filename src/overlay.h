#pragma once

#include <QObject>
#include <QRegion>
#include <QWindow>

class Overlay : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool onLeft READ onLeft NOTIFY sideChanged)
public:
    Q_INVOKABLE void attach(QWindow *window);
    Q_INVOKABLE void setMenuVisible(bool visible);
    Q_INVOKABLE void switchSide();
    Q_INVOKABLE void setChatVisible(bool visible);
    bool onLeft() const { return left; }
signals:
    void sideChanged();

private:
    void position();
    QWindow *window = nullptr;
    QRegion silhouette;
    bool left = false;
};
