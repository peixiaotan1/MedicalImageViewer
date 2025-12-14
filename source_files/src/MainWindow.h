#ifndef MAINWINDOW_H
#define MAINWINDOW_H

// Qt UI Includes
#include <QMainWindow>
#include <QFileDialog>
#include <QLabel>
#include <QSlider>
#include <QSpinBox>
#include <QListWidget>
#include <QMenuBar>
#include <QMenu>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QSplitter>
#include <QStackedWidget>
#include <QGridLayout>
#include <QDockWidget>
#include <QMap>
#include <QKeyEvent>

// Project-specific Includes
#include "DicomImageWidget.h"
#include "DicomReader.h"
#include "rcdialog.h"

// OpenCV Includes
#include <opencv2/core/types.hpp> // For cv::Rect

// The main application window, managing UI, layouts, and user interaction.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    // Handles keyboard events, specifically for arrow-key navigation.
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    // --- File Menu Slots ---
    void openFile();
    void openDirectory();
    void onFileSelected(QListWidgetItem *item);

    // --- Navigation Slots ---
    void nextImage();
    void previousImage();
    void nextFrame();
    void previousFrame();

    // --- Layout Slots ---
    void setSingleView();
    void setDualView();
    void setTripleView();
    void setQuadView();

    // --- Windowing Slots ---
    void brightnessUp();
    void brightnessDown();
    void contrastUp();
    void contrastDown();
    void resetWindowing();

    // --- Active Widget Control Slots ---
    void zoomActiveIn();
    void zoomActiveOut();
    void resetActiveZoom();
    void enableActiveAreaZoom();

    // --- Analysis Slots ---
    void performAnalysis();
    void onAnalysisResultSelected(QListWidgetItem *item);

    // --- Other Slots ---
    void openReconstructDialog();
    void updateWindowLevel(int value); // Placeholder
    void updateZoom(int value);        // Placeholder

private:
    // --- UI Setup Functions ---
    void createMenus();
    void createToolBars();
    void createStatusBar();
    void createAnalysisDock();
    void setupLayouts();

    // --- Image Loading ---
    void loadImagesForCurrentLayout();

    // --- UI State ---
    void updateNavigationButtons();
    void clearInfoPanel();

    // --- View Management ---
    QStackedWidget *viewStack; // Holds the different layout widgets (1x1, 1x2, etc.)

    // View 1: 1x1
    DicomImageWidget *singleImageWidget;
    DicomReader *singleDicomReader;

    // View 2: 1x2
    QWidget *dualViewWidget;
    QList<DicomImageWidget *> dualWidgets;
    QList<DicomReader *> dualReaders;

    // View 3: 2+1
    QWidget *tripleViewWidget;
    QList<DicomImageWidget *> tripleWidgets;
    QList<DicomReader *> tripleReaders;

    // View 4: 2x2
    QWidget *quadViewWidget;
    QList<DicomImageWidget *> quadWidgets;
    QList<DicomReader *> quadReaders;

    // --- Active Widget Tracking ---
    DicomImageWidget *activeImageWidget;                       // The last widget the user clicked on.
    QMap<DicomImageWidget *, DicomReader *> widgetToReaderMap; // Links a view to its data.

    // --- Analysis Elements ---
    QDockWidget *analysisDockWidget;
    QListWidget *analysisResultsList;
    QAction *analysisAction;
    QVector<cv::Rect> brightSpotRects; // Stores OpenCV bounding boxes.

    // --- Menus and Actions ---
    QMenu *fileMenu;
    QMenu *viewMenu;
    QMenu *layoutMenu;
    QMenu *navigationMenu;
    QMenu *reconstructionMenu;

    QToolBar *toolBar;
    QAction *openAction;
    QAction *openDirAction;
    QAction *zoomInAction;
    QAction *zoomOutAction;
    QAction *resetZoomAction;
    QAction *previousAction;
    QAction *nextAction;
    QAction *reconstructAction;
    QAction *areaZoomAction;

    // Windowing Actions
    QAction *brightnessUpAction;
    QAction *brightnessDownAction;
    QAction *contrastUpAction;
    QAction *contrastDownAction;
    QAction *resetWindowingAction;

    // Layout Actions
    QAction *singleViewAction;
    QAction *dualViewAction;
    QAction *tripleViewAction;
    QAction *quadViewAction;

    // --- UI Components ---
    QLabel *statusLabel;
    QSlider *windowLevelSlider; // Placeholder
    QSpinBox *zoomSpinBox;      // Placeholder
    QListWidget *fileListWidget;
    QStringList dicomFiles;
    int currentFileIndex;
    QLabel *positionLabel;
};

#endif // MAINWINDOW_H
