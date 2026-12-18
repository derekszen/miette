#include "overlay.h"

#include <LayerShellQt/Window>
#include <QGuiApplication>
#include <QPainter>
#include <QSvgRenderer>

using Layer = LayerShellQt::Window;

namespace {
// Keep the hit region still through breathing and ear flicks. Only the artwork
// receives input, not its rectangular backdrop, shadow, or floating hearts.
QRegion inputRegion(QSize size) {
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.scale(size.width() / 320., size.height() / 360.);
    for (const auto *part : {"tail", "body", "head", "ear"}) {
        QSvgRenderer svg(QString(":/art/%1.svg").arg(part));
        svg.render(&painter, QRectF(0, 0, 320, 360));
        if (QLatin1String(part) == "ear") {
            painter.translate(308, 0);
            painter.scale(-1, 1);
            svg.render(&painter, QRectF(0, 0, 320, 360));
        }
    }
    painter.end();
    QRegion region;
    for (int y = 0; y < image.height(); ++y) {
        const auto *row = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        int start = -1;
        for (int x = 0; x <= image.width(); ++x) {
            const bool ink = x < image.width() && qAlpha(row[x]) >= 64;
            if (ink && start < 0)
                start = x;
            if (!ink && start >= 0) {
                region += QRect(start, y, x - start, 1);
                start = -1;
            }
        }
    }
    return region;
}
}

void Overlay::attach(QWindow *target) {
    window = target;
    if (QGuiApplication::platformName().startsWith("wayland")) {
        auto *layer = Layer::get(window);
        layer->setScope("miette");
        layer->setLayer(Layer::LayerTop);
        layer->setKeyboardInteractivity(Layer::KeyboardInteractivityOnDemand);
        layer->setActivateOnShow(false);
        layer->setExclusiveZone(0);
        layer->setMargins(QMargins(12, 0, 12, 4));
    }
    position();
    silhouette = inputRegion(window->size());
    setMenuVisible(false);
}

void Overlay::position() {
    if (QGuiApplication::platformName().startsWith("wayland")) {
        Layer::get(window)->setAnchors(Layer::Anchors(Layer::AnchorBottom) | (left ? Layer::AnchorLeft : Layer::AnchorRight));
    } else {
        const auto area = window->screen()->availableGeometry();
        window->setPosition(left ? area.left() + 12 : area.right() - window->width() - 12,
                            area.bottom() - window->height() - 4);
    }
}

void Overlay::switchSide() {
    left = !left;
    position();
    emit sideChanged();
}

void Overlay::setChatVisible(bool visible) {
    // The avatar keeps the same physical corner as the chat opens alongside it.
    const QSize size = visible ? QSize(656, 480) : QSize(256, 288);
    window->resize(size);
    if (QGuiApplication::platformName().startsWith("wayland"))
        Layer::get(window)->setDesiredSize(size);
    position();
    if (!visible) {
        setMenuVisible(false);
        return;
    }
    const QRect panel(left ? 266 : 0, 0, 390, size.height());
    window->setMask(silhouette.translated(left ? 0 : 400, 192) + panel);
}

void Overlay::setMenuVisible(bool visible) {
    if (window)
        window->setMask(visible ? QRegion() : silhouette);
}
