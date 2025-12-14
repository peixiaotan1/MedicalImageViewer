#ifndef DICOMIMAGEWIDGET_H
#define DICOMIMAGEWIDGET_H

#include <QWidget>
#include <QImage>
#include <QPixmap>
#include <QPainter>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QRubberBand>
#include <QVector>

// Custom QWidget for displaying a QImage with pan, zoom,
// area-zoom, and analysis overlay capabilities.
class DicomImageWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DicomImageWidget(QWidget *parent = nullptr);

    // --- Image and Overlay Controls ---
    void setImage(const QImage &image);
    void setAnalysisRois(const QVector<QRect> &rois);
    void clearAnalysisRois();

    // --- View Controls ---
    void zoomIn(bool fromWheel);
    void zoomOut(bool fromWheel);
    void resetZoom();
    void zoomToArea(const QRect &area);
    void setAreaZoomMode(bool enabled);

signals:
    // Emitted when the widget is clicked, to set it as the "active" view.
    void focused();

protected:
    // --- Qt Event Overrides ---
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    // --- Image Data ---
    QImage originalImage;   // The full-resolution source image.
    QPixmap displayPixmap;  // The scaled/cached pixmap for fast drawing.
    QRect imageDisplayRect; // The pixmap's current position and size in the widget.

    // --- View State ---
    double zoomFactor;
    QPoint panOffset;
    QPoint lastPanPoint;
    bool panning;

    // --- Area Zoom State ---
    bool areaZoomMode;
    QPoint areaZoomStart;
    QRubberBand *rubberBand;

    // --- Analysis ---
    QVector<QRect> analysisRois; // Stores bounding boxes from OpenCV.

    // --- Private Helpers ---
    void updateDisplayPixmap();                           // Re-scales originalImage to displayPixmap.
    QPoint widgetToImagePoint(const QPoint &widgetPoint); // Converts widget coords to image coords.
    QRect widgetToImageRect(const QRect &widgetRect);     // Converts widget rect to image rect.
};

#endif // DICOMIMAGEWIDGET_H