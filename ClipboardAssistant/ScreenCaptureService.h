#pragma once

#include <QDialog>
#include <QPixmap>
#include <QRect>

class QMimeData;
class QWidget;
struct SelectionState;

class SnippetOverlay : public QDialog {
    Q_OBJECT
public:
    explicit SnippetOverlay(const QPixmap& fullCanvas,
                            const QRect& screenGeo,
                            const QRect& totalGeo,
                            SelectionState* state,
                            QWidget* parent = nullptr);
    QPixmap selectedPixmap() const;

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    QRect selectedRect() const;
    const QPixmap& m_fullCanvas;
    QRect m_screenGeo; // Geometry in global logical coordinates
    QRect m_totalGeo;  // Total bounding box of all screens
    SelectionState* m_state = nullptr;
};

class ScreenCaptureService {
public:
    static QMimeData* captureRegion(QWidget* hostWindow, bool restoreWindow);
};

