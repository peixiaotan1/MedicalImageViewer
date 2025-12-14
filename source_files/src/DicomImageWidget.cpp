#include "DicomImageWidget.h"
#include <QPainter>

// Constructor: Initializes view settings and interaction tools.
DicomImageWidget::DicomImageWidget(QWidget *parent)
    : QWidget(parent), zoomFactor(1.0), panning(false), areaZoomMode(false)
{
    // Allow mouseMoveEvents even when no mouse button is pressed
    setMouseTracking(true);
    // Initialize the rubber band for area zoom
    rubberBand = new QRubberBand(QRubberBand::Rectangle, this);
    analysisRois.clear();
}

// Sets a new base image, clears analysis, and resets the view.
void DicomImageWidget::setImage(const QImage &image)
{
    originalImage = image;
    clearAnalysisRois();
    resetZoom();
}

// Stores a list of rectangles (from analysis) to be drawn on the image.
void DicomImageWidget::setAnalysisRois(const QVector<QRect> &rois)
{
    analysisRois = rois;
    update(); // Trigger a repaint
}

// Clears all analysis rectangles from the view.
void DicomImageWidget::clearAnalysisRois()
{
    if (!analysisRois.isEmpty())
    {
        analysisRois.clear();
        update(); // Trigger a repaint
    }
}

// Zooms in, keeping the point under the mouse cursor centered.
// true:  called by scroll wheel
// false: called by button
void DicomImageWidget::zoomIn(bool fromWheel)
{
    QPoint cursorPos;
    if(fromWheel)
    {
        cursorPos = mapFromGlobal(QCursor::pos());
    }else{
        cursorPos = rect().center();
    }

    QPoint imgPt = widgetToImagePoint(cursorPos); // Get image coordinate under cursor
    zoomFactor *= 1.05;
    updateDisplayPixmap();

    // Recalculate pan offset to keep the cursor point stationary
    int x = (width() - displayPixmap.width()) / 2 + panOffset.x();
    int y = (height() - displayPixmap.height()) / 2 + panOffset.y();
    QPoint newPt(x + imgPt.x() * zoomFactor, y + imgPt.y() * zoomFactor);
    panOffset += cursorPos - newPt;
    update();
}

// Zooms out, keeping the point under the mouse cursor centered.
void DicomImageWidget::zoomOut(bool fromWheel)
{
    QPoint cursorPos;
    if(fromWheel)
    {
        cursorPos = mapFromGlobal(QCursor::pos());
    }else{
        cursorPos = rect().center();
    }
    
    QPoint imgPt = widgetToImagePoint(cursorPos);
    zoomFactor /= 1.05;
    if (zoomFactor < 0.1)
        zoomFactor = 0.1; // Set a minimum zoom
    updateDisplayPixmap();

    // Recalculate pan offset to keep the cursor point stationary
    int x = (width() - displayPixmap.width()) / 2 + panOffset.x();
    int y = (height() - displayPixmap.height()) / 2 + panOffset.y();
    QPoint newPt(x + imgPt.x() * zoomFactor, y + imgPt.y() * zoomFactor);
    panOffset += cursorPos - newPt;
    update();
}

// Resets zoom to 1.0 and re-centers the image.
void DicomImageWidget::resetZoom()
{
    zoomFactor = 1.0;
    panOffset = QPoint(0, 0);
    updateDisplayPixmap();
    update();
}

// Zooms and pans to fit a specific rectangle (in image coordinates) to the view.
void DicomImageWidget::zoomToArea(const QRect &area)
{
    if (originalImage.isNull() || area.isEmpty())
        return;

    // Calculate the best zoom factor to fit the area
    double wRatio = (double)width() / area.width();
    double hRatio = (double)height() / area.height();
    zoomFactor = qMin(wRatio, hRatio) * 0.9; // 90% to leave a small margin
    if (zoomFactor > 20.0)                   // Cap max zoom
        zoomFactor = 20.0;

    // Calculate the pan offset to center the new area
    QPointF center = area.center();
    panOffset = QPoint(width() / 2.0 - center.x() * zoomFactor, height() / 2.0 - center.y() * zoomFactor);

    updateDisplayPixmap();
    update();
}

// Re-generates the cached 'displayPixmap' by scaling the 'originalImage'.
void DicomImageWidget::updateDisplayPixmap()
{
    if (originalImage.isNull())
    {
        displayPixmap = QPixmap();
        return;
    }
    // Create a new scaled pixmap for smooth drawing
    displayPixmap = QPixmap::fromImage(originalImage.scaled(originalImage.size() * zoomFactor,
                                                            Qt::KeepAspectRatio,
                                                            Qt::SmoothTransformation));
}

// Main paint event for drawing the widget.
void DicomImageWidget::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::darkGray); // Draw a dark gray background

    if (!displayPixmap.isNull())
    {
        // Calculate the top-left corner to draw the pixmap (centered + panned)
        int x = (width() - displayPixmap.width()) / 2 + panOffset.x();
        int y = (height() - displayPixmap.height()) / 2 + panOffset.y();
        imageDisplayRect = QRect(x, y, displayPixmap.width(), displayPixmap.height());

        // Draw the image
        p.drawPixmap(x, y, displayPixmap);

        // Draw any analysis rectangles (ROIs) over the image
        if (!analysisRois.isEmpty())
        {
            QPen pen(Qt::red);
            pen.setWidthF(qMax(1.0, 2.0 / zoomFactor)); // Make line width scale with zoom
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);

            // Draw each rectangle, scaled and translated
            for (const QRect &r : analysisRois)
            {
                QRectF scaled(r.x() * zoomFactor, r.y() * zoomFactor,
                              r.width() * zoomFactor, r.height() * zoomFactor);
                p.drawRect(scaled.translated(imageDisplayRect.topLeft()));
            }
        }
    }
    else
    {
        // If no image is loaded, draw placeholder text
        p.setPen(Qt::white);
        p.drawText(rect(), Qt::AlignCenter, "No Image");
    }
}

// Handles mouse press events for panning and area zoom.
void DicomImageWidget::mousePressEvent(QMouseEvent *e)
{
    emit focused(); // Tell MainWindow this widget is now active

    if (areaZoomMode && e->button() == Qt::LeftButton)
    {
        // Start drawing the area zoom rubber band
        areaZoomStart = e->pos();
        rubberBand->setGeometry(QRect(areaZoomStart, QSize()));
        rubberBand->show();
    }
    else if (e->button() == Qt::LeftButton && !displayPixmap.isNull())
    {
        // Start panning
        panning = true;
        lastPanPoint = e->pos();
        setCursor(Qt::ClosedHandCursor);
    }
}

// Handles mouse movement for panning or drawing the rubber band.
void DicomImageWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (areaZoomMode && rubberBand->isVisible())
    {
        // Update rubber band geometry
        rubberBand->setGeometry(QRect(areaZoomStart, e->pos()).normalized());
    }
    else if (panning)
    {
        // Update pan offset based on mouse delta
        panOffset += e->pos() - lastPanPoint;
        lastPanPoint = e->pos();
        update(); // Redraw at new pan position
    }
}

// Handles mouse release to stop panning or finalize area zoom.
void DicomImageWidget::mouseReleaseEvent(QMouseEvent *e)
{
    if (areaZoomMode && rubberBand->isVisible())
    {
        // Finalize area zoom
        QRect rect = rubberBand->geometry();
        rubberBand->hide();
        if (rect.width() > 10) // Only zoom if rect is a reasonable size
            zoomToArea(widgetToImageRect(rect));
        setAreaZoomMode(false); // Exit area zoom mode
    }
    else if (e->button() == Qt::LeftButton)
    {
        // Stop panning
        panning = false;
        setCursor(areaZoomMode ? Qt::CrossCursor : Qt::ArrowCursor);
    }
}

// Toggles area zoom mode on or off and updates the cursor.
void DicomImageWidget::setAreaZoomMode(bool e)
{
    areaZoomMode = e;
    setCursor(e ? Qt::CrossCursor : Qt::ArrowCursor);
    if (!e) // Hide rubber band if mode is turned off
        rubberBand->hide();
}

// Handles the mouse wheel for zooming in and out.
void DicomImageWidget::wheelEvent(QWheelEvent *e)
{
    if (e->angleDelta().y() > 0)
        zoomIn(true);
    else
        zoomOut(true);
}

// Helper to convert a point from widget coordinates to original image coordinates.
QPoint DicomImageWidget::widgetToImagePoint(const QPoint &p)
{
    if (imageDisplayRect.isEmpty() || !imageDisplayRect.contains(p))
        return QPoint(); // Not on the image

    // Translate point to be relative to pixmap's top-left, then un-scale
    QPointF pt((p.x() - imageDisplayRect.x()) / zoomFactor,
               (p.y() - imageDisplayRect.y()) / zoomFactor);

    // Clamp the point to be within the original image bounds
    return QPoint(qBound(0, (int)pt.x(), originalImage.width() - 1),
                  qBound(0, (int)pt.y(), originalImage.height() - 1));
}

// Helper to convert a rectangle from widget coordinates to original image coordinates.
QRect DicomImageWidget::widgetToImageRect(const QRect &r)
{
    // Convert the top-left and bottom-right corners and normalize
    return QRect(widgetToImagePoint(r.topLeft()),
                 widgetToImagePoint(r.bottomRight()))
        .normalized();
}