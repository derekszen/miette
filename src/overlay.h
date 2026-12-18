#pragma once

#include <QObject>
#include <QRegion>
#include <QWindow>

class Overlay : public QObject {
    Q_OBJECT
public:
    Q_INVOKABLE void attach(QWindow *window);
    Q_INVOKABLE void setMenuVisible(bool visible);
    Q_INVOKABLE void switchSide();

private:
    void position();
    QWindow *window = nullptr;
    QRegion silhouette;
    bool left = false;
};
