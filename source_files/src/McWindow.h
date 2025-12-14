#ifndef MCWINDOW_H
#define MCWINDOW_H

#include "marching_cubes.h"
#include <QWidget>
#include <QLabel>
#include <QMenuBar>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QSplitter>

class McWindow : public QWidget
{
    Q_OBJECT

public:
    explicit McWindow(QWidget *parent = nullptr, GLuint resolution = 100, float stretch = 1.0, int axis = 0, const std::vector<cv::Mat> &mats = {});
    ~McWindow();

private:
    void updateStatusBar();

    GL_Widget *gl_widget;         // Central OpenGL widget
    QLabel *statusTextLabel;      // Status text label
    QMenuBar *menuBar;            // Local menu bar
    QStatusBar *statusBar;        // Local status bar
    QSplitter *mainSplitter;


private slots:
    // Partition modes
    //void PR1();
    //void PR2();

    // Polygon modes
    void PG1();
    void PG2();

    // Projection modes
    //void PJ1();
    //void PJ2();

    // Blending modes
    void BL1();
    void BL2();
};

#endif // MCWINDOW_H
