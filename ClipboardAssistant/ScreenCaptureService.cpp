#include "ScreenCaptureService.h"
#include <QApplication>
#include <QEventLoop>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QList>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPen>
#include <QPoint>
#include <QScreen>
#include <QShortcut>
#include <QThread>
#include <QTimer>
#include <windows.h>

struct SelectionState {
    QRect selectionRect; // Global logical coordinates
    bool isSelecting = false;
    QPoint startPoint;   // Global logical coordinates
    bool accepted = false;
    QList<SnippetOverlay*> overlays;
};

SnippetOverlay::SnippetOverlay(const QPixmap& fullCanvas,
                               const QRect& screenGeo,
                               const QRect& totalGeo,
                               SelectionState* state,
                               QWidget* parent)
    : QDialog(parent)
    , m_fullCanvas(fullCanvas)
    , m_screenGeo(screenGeo)
    , m_totalGeo(totalGeo)
    , m_state(state)
{
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Tool);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::CrossCursor);
    setGeometry(screenGeo);

    QShortcut* escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::ApplicationShortcut);
    connect(escapeShortcut, &QShortcut::activated, this, [this]() {
        m_state->isSelecting = false;
        m_state->accepted = false;
        reject();
    });
}

QRect SnippetOverlay::selectedRect() const
{
    return m_state->selectionRect.normalized();
}

QPixmap SnippetOverlay::selectedPixmap() const
{
    QRect r = selectedRect();
    if (r.isEmpty()) return QPixmap();

    r.translate(-m_totalGeo.topLeft());

    const qreal dpr = m_fullCanvas.devicePixelRatio();
    const QRect pixelRect(
        qRound(r.x() * dpr),
        qRound(r.y() * dpr),
        qRound(r.width() * dpr),
        qRound(r.height() * dpr));

    QPixmap result = m_fullCanvas.copy(pixelRect);
    result.setDevicePixelRatio(dpr);
    return result;
}

void SnippetOverlay::paintEvent(QPaintEvent* event)
{
    Q_UNUSED(event);
    QPainter painter(this);

    const qreal dpr = m_fullCanvas.devicePixelRatio();
    const QRect sourceRect(
        qRound((m_screenGeo.x() - m_totalGeo.x()) * dpr),
        qRound((m_screenGeo.y() - m_totalGeo.y()) * dpr),
        qRound(m_screenGeo.width() * dpr),
        qRound(m_screenGeo.height() * dpr));

    painter.drawPixmap(rect(), m_fullCanvas, sourceRect);

    const QColor dimColor(0, 0, 0, 120);
    const QRect r = selectedRect();
    const QRect localR = r.translated(-m_screenGeo.topLeft());

    if (r.isEmpty()) {
        painter.fillRect(rect(), dimColor);
    } else {
        painter.fillRect(0, 0, width(), localR.top(), dimColor);
        painter.fillRect(0, localR.bottom() + 1, width(), height() - localR.bottom(), dimColor);
        painter.fillRect(0, localR.top(), localR.left(), localR.height(), dimColor);
        painter.fillRect(localR.right() + 1, localR.top(), width() - localR.right(), localR.height(), dimColor);

        painter.setPen(QPen(Qt::red, 2));
        painter.drawRect(localR);

        const QString sizeText = QString("%1 x %2").arg(r.width()).arg(r.height());
        painter.setPen(Qt::white);
        painter.drawText(localR.topLeft() - QPoint(0, 5), sizeText);
    }
}

void SnippetOverlay::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton) {
        m_state->startPoint = event->globalPosition().toPoint();
        m_state->selectionRect = QRect(m_state->startPoint, QSize());
        m_state->isSelecting = true;
        for (auto* o : m_state->overlays) o->update();
    }
}

void SnippetOverlay::mouseMoveEvent(QMouseEvent* event)
{
    if (m_state->isSelecting) {
        m_state->selectionRect = QRect(m_state->startPoint, event->globalPosition().toPoint());
        for (auto* o : m_state->overlays) o->update();
    }
}

void SnippetOverlay::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_state->isSelecting) {
        m_state->isSelecting = false;
        m_state->accepted = !selectedRect().isEmpty();
        accept();
    }
}

void SnippetOverlay::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        m_state->isSelecting = false;
        m_state->accepted = false;
        reject();
    } else {
        QDialog::keyPressEvent(event);
    }
}

QMimeData* ScreenCaptureService::captureRegion(QWidget* hostWindow, bool restoreWindow)
{
    const bool wasVisible = hostWindow && hostWindow->isVisible();
    if (wasVisible) {
        hostWindow->hide();
        QApplication::processEvents();
        QThread::msleep(250);
    }

    QMimeData* resultData = nullptr;
    const QList<QScreen*> screens = QGuiApplication::screens();
    if (!screens.isEmpty()) {
        QRect totalGeo;
        qreal maxDpr = 1.0;
        for (QScreen* screen : screens) {
            totalGeo = totalGeo.united(screen->geometry());
            if (screen->devicePixelRatio() > maxDpr) maxDpr = screen->devicePixelRatio();
        }

        QPixmap fullCanvas(totalGeo.size() * maxDpr);
        fullCanvas.setDevicePixelRatio(maxDpr);
        fullCanvas.fill(Qt::black);

        {
            QPainter p(&fullCanvas);
            for (QScreen* screen : screens) {
                QPixmap screenPixmap = screen->grabWindow(0);
                screenPixmap.setDevicePixelRatio(screen->devicePixelRatio());
                p.drawPixmap(screen->geometry().topLeft() - totalGeo.topLeft(), screenPixmap);
            }
        }

        SelectionState state;
        QEventLoop loop;
        QTimer escapePollTimer;
        escapePollTimer.setInterval(30);
        QObject::connect(&escapePollTimer, &QTimer::timeout, &loop, [&]() {
            if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) == 0) return;

            state.isSelecting = false;
            state.accepted = false;
            for (auto* overlay : state.overlays) {
                if (overlay && overlay->isVisible()) {
                    overlay->reject();
                }
            }
        });
        escapePollTimer.start();

        for (QScreen* screen : screens) {
            SnippetOverlay* overlay = new SnippetOverlay(fullCanvas, screen->geometry(), totalGeo, &state);
            overlay->setScreen(screen);
            state.overlays.append(overlay);
            QObject::connect(overlay, &QDialog::finished, &loop, [&]() {
                for (auto* o : state.overlays) {
                    if (o->isVisible()) {
                        o->blockSignals(true);
                        o->hide();
                        o->blockSignals(false);
                    }
                }
                loop.quit();
            });
            overlay->show();
        }

        loop.exec();
        escapePollTimer.stop();

        if (state.accepted && !state.overlays.isEmpty()) {
            const QPixmap result = state.overlays.first()->selectedPixmap();
            if (!result.isNull()) {
                resultData = new QMimeData();
                resultData->setImageData(result.toImage());
            }
        }

        qDeleteAll(state.overlays);
    }

    if (wasVisible && restoreWindow) {
        hostWindow->show();
        hostWindow->activateWindow();
    }
    return resultData;
}

