#include "McWindow.h"
#include <QMenu>
#include <QFrame>

McWindow::McWindow(QWidget *parent, GLuint resolution, float stretch, int axis, const std::vector<cv::Mat> &mats)
    : QWidget(parent)
{
    gl_widget = new GL_Widget(nullptr, resolution, stretch, axis, mats);
    statusTextLabel = new QLabel(this);
    menuBar = new QMenuBar(this);
    statusBar = new QStatusBar(this);
    mainSplitter = new QSplitter(Qt::Vertical, this);

    // Menus
    //QMenu *patMenu = new QMenu(tr("&Partition Mode"), this);
    QMenu *polMenu = new QMenu(tr("&Polygon Mode"), this);
    //QMenu *proMenu = new QMenu(tr("&Projection Mode"), this);
    QMenu *bldMenu = new QMenu(tr("&Blending Mode"), this);

    //menuBar->addMenu(patMenu);
    menuBar->addMenu(polMenu);
    //menuBar->addMenu(proMenu);
    menuBar->addMenu(bldMenu);

    // Actions
    //patMenu->addAction(tr("Cubes"), this, &McWindow::PR1);
    //patMenu->addAction(tr("Tetrahedrons"), this, &McWindow::PR2);

    polMenu->addAction(tr("Filled Triangles"), this, &McWindow::PG1);
    polMenu->addAction(tr("Wireframe"), this, &McWindow::PG2);

    //proMenu->addAction(tr("Orthographic"), this, &McWindow::PJ1);
    //proMenu->addAction(tr("Perspective"), this, &McWindow::PJ2);

    bldMenu->addAction(tr("On"), this, &McWindow::BL1);
    bldMenu->addAction(tr("Off"), this, &McWindow::BL2);

    // Status bar
    updateStatusBar();

    // Layout
    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setMenuBar(menuBar);
    mainSplitter->addWidget(gl_widget);
    mainSplitter->addWidget(statusBar);
    layout->addWidget(mainSplitter);
    setLayout(layout);

    setWindowTitle("3D Reconstruction Viewer");
    resize(800, 600);
    setWindowFlag(Qt::WindowStaysOnTopHint, true);
    show();
    raise();
    activateWindow();
}

McWindow::~McWindow()
{
    delete gl_widget;
}

//void McWindow::PR1() { gl_widget->Partition_Mode(1); }
//void McWindow::PR2() { gl_widget->Partition_Mode(2); }
void McWindow::PG1() { gl_widget->Polygon_Mode(1); }
void McWindow::PG2() { gl_widget->Polygon_Mode(2); }
//void McWindow::PJ1() { gl_widget->Projection_Mode(1); }
//void McWindow::PJ2() { gl_widget->Projection_Mode(2); }
void McWindow::BL1() { gl_widget->Blending_Mode(1); }
void McWindow::BL2() { gl_widget->Blending_Mode(2); }

void McWindow::updateStatusBar()
{
    statusTextLabel->setText("Marching Cubes 3D Reconstruction | OpenGL Active");
    statusTextLabel->setAlignment(Qt::AlignHCenter);
    statusTextLabel->setFrameStyle(QFrame::Panel | QFrame::Raised);
    statusTextLabel->setLineWidth(2);
    statusBar->addWidget(statusTextLabel, 1);
}
