#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QSplitter>
#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <QStackedWidget>
#include <QGridLayout>
#include <QDockWidget>
#include <QKeyEvent>

// OpenCV Includes
#include <opencv2/core.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/imgcodecs.hpp>

// Helper function to convert a QImage to an 8-bit OpenCV Mat.
cv::Mat QImageToCvMat(const QImage &inImage)
{
    if (inImage.format() == QImage::Format_Grayscale8)
    {
        // Direct conversion for 8-bit grayscale
        cv::Mat mat(inImage.height(), inImage.width(), CV_8UC1,
                    const_cast<uchar *>(inImage.constBits()), inImage.bytesPerLine());
        return mat.clone();
    }
    else if (inImage.format() == QImage::Format_RGB888 || inImage.format() == QImage::Format_RGB32)
    {
        // Convert RGB formats
        QImage swapped = inImage.convertToFormat(QImage::Format_RGB888);
        return cv::Mat(swapped.height(), swapped.width(), CV_8UC3,
                       const_cast<uchar *>(swapped.constBits()), swapped.bytesPerLine())
            .clone();
    }
    return cv::Mat();
}

// Constructor for the main application window.
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      singleDicomReader(new DicomReader),
      currentFileIndex(-1),
      activeImageWidget(nullptr)
{
    setWindowTitle("DICOM Image Viewer");
    setMinimumSize(1000, 700);

    QString splitterStyle =  "QSplitter::handle {"
                            "    background-color: #333333;"
                            "}";

    // Set up the central widget and main horizontal layout
    QWidget *centralWidget = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(centralWidget);
    QSplitter *mainSplitter = new QSplitter(Qt::Horizontal, centralWidget);

    // --- Left Panel: File List ---
    QWidget *filePanel = new QWidget;
    QVBoxLayout *fileLayout = new QVBoxLayout(filePanel);
    QGroupBox *fileGroup = new QGroupBox("DICOM Files");
    fileListWidget = new QListWidget;
    connect(fileListWidget, &QListWidget::itemClicked, this, &MainWindow::onFileSelected);
    QVBoxLayout *fileGroupLayout = new QVBoxLayout(fileGroup);
    fileGroupLayout->addWidget(fileListWidget);
    fileLayout->addWidget(fileGroup);
    filePanel->setMaximumWidth(250);

    // --- Center/Right Panel: Content ---
    QSplitter *contentSplitter = new QSplitter(Qt::Horizontal);

    mainSplitter->setHandleWidth(10);
    contentSplitter->setHandleWidth(10);
    mainSplitter->setStyleSheet(splitterStyle);
    contentSplitter->setStyleSheet(splitterStyle);

    // Center Panel: View Stack (holds 1x1, 1x2, 2x2, etc.)
    viewStack = new QStackedWidget;
    viewStack->setMinimumWidth(400);
    setupLayouts(); // Create all the layout widgets
    viewStack->addWidget(singleImageWidget);
    viewStack->addWidget(dualViewWidget);
    viewStack->addWidget(tripleViewWidget);
    viewStack->addWidget(quadViewWidget);
    contentSplitter->addWidget(viewStack);

    // Right Panel: DICOM Info
    QWidget *infoPanel = new QWidget;
    QVBoxLayout *infoLayout = new QVBoxLayout(infoPanel);
    QGroupBox *patientGroup = new QGroupBox("Patient Information");
    QTextEdit *patientInfo = new QTextEdit;
    patientInfo->setReadOnly(true);
    patientInfo->setObjectName("patientInfo");
    QVBoxLayout *patientLayout = new QVBoxLayout(patientGroup);
    patientLayout->addWidget(patientInfo);
    QGroupBox *studyGroup = new QGroupBox("Study Information");
    QTextEdit *studyInfo = new QTextEdit;
    studyInfo->setReadOnly(true);
    studyInfo->setObjectName("studyInfo");
    QVBoxLayout *studyLayout = new QVBoxLayout(studyGroup);
    studyLayout->addWidget(studyInfo);
    infoLayout->addWidget(patientGroup);
    infoLayout->addWidget(studyGroup);
    infoLayout->addStretch();
    contentSplitter->addWidget(infoPanel);
    infoPanel->setMaximumWidth(200);

    // Set splitter sizes (3:1 ratio for image vs info)
    contentSplitter->setStretchFactor(0, 3);
    contentSplitter->setStretchFactor(1, 1);

    // Add panels to main splitter
    mainSplitter->addWidget(filePanel);
    mainSplitter->addWidget(contentSplitter);
    mainSplitter->setStretchFactor(0, 0);
    mainSplitter->setStretchFactor(1, 1);

    // Finalize layout
    mainLayout->addWidget(mainSplitter);
    setCentralWidget(centralWidget);

    // Create menus, toolbars, and status bar
    createMenus();
    createToolBars();
    createStatusBar();
    createAnalysisDock();

    setSingleView();                 // Start in 1x1 view
    setFocusPolicy(Qt::StrongFocus); // Allow window to receive key presses
}

// Destructor. Cleans up all DicomReader objects.
MainWindow::~MainWindow()
{
    delete singleDicomReader;
    qDeleteAll(dualReaders);
    qDeleteAll(tripleReaders);
    qDeleteAll(quadReaders);
}

// Creates and configures all layout widgets (1x1, 1x2, 2+1, 2x2).
void MainWindow::setupLayouts()
{
    // Layout 1: Single View
    singleImageWidget = new DicomImageWidget;
    widgetToReaderMap.insert(singleImageWidget, singleDicomReader);
    connect(singleImageWidget, &DicomImageWidget::focused, this, [this]()
            { activeImageWidget = singleImageWidget; });

    // Layout 2: Dual View (1x2)
    dualViewWidget = new QWidget;
    QHBoxLayout *dualLayout = new QHBoxLayout(dualViewWidget);
    dualLayout->setSpacing(1);
    dualLayout->setContentsMargins(0, 0, 0, 0);
    for (int i = 0; i < 2; ++i)
    {
        DicomImageWidget *w = new DicomImageWidget;
        DicomReader *r = new DicomReader;
        dualWidgets.append(w);
        dualReaders.append(r);
        dualLayout->addWidget(w);
        widgetToReaderMap.insert(w, r);
        connect(w, &DicomImageWidget::focused, this, [this, w]()
                { activeImageWidget = w; });
    }

    // Layout 3: Triple View (2 Top, 1 Bottom)
    tripleViewWidget = new QWidget;
    QGridLayout *tripleLayout = new QGridLayout(tripleViewWidget);
    tripleLayout->setSpacing(1);
    tripleLayout->setContentsMargins(0, 0, 0, 0);
    for (int i = 0; i < 3; ++i)
    {
        DicomImageWidget *w = new DicomImageWidget;
        DicomReader *r = new DicomReader;
        tripleWidgets.append(w);
        tripleReaders.append(r);
        widgetToReaderMap.insert(w, r);
        connect(w, &DicomImageWidget::focused, this, [this, w]()
                { activeImageWidget = w; });
    }
    tripleLayout->addWidget(tripleWidgets[0], 0, 0);       // Top-left
    tripleLayout->addWidget(tripleWidgets[1], 0, 1);       // Top-right
    tripleLayout->addWidget(tripleWidgets[2], 1, 0, 1, 2); // Bottom-full

    // Layout 4: Quad View (2x2)
    quadViewWidget = new QWidget;
    QGridLayout *quadLayout = new QGridLayout(quadViewWidget);
    quadLayout->setSpacing(1);
    quadLayout->setContentsMargins(0, 0, 0, 0);
    for (int i = 0; i < 4; ++i)
    {
        DicomImageWidget *w = new DicomImageWidget;
        DicomReader *r = new DicomReader;
        quadWidgets.append(w);
        quadReaders.append(r);
        quadLayout->addWidget(w, i / 2, i % 2); // Adds to 0,0 0,1 1,0 1,1
        widgetToReaderMap.insert(w, r);
        connect(w, &DicomImageWidget::focused, this, [this, w]()
                { activeImageWidget = w; });
    }
}

// Creates the main menu bar and all its actions.
void MainWindow::createMenus()
{
    // File Menu
    fileMenu = menuBar()->addMenu("&File");
    openAction = fileMenu->addAction("&Open File", this, &MainWindow::openFile);
    openDirAction = fileMenu->addAction("Open &Directory", this, &MainWindow::openDirectory);

    // View Menu
    viewMenu = menuBar()->addMenu("&View");
    layoutMenu = viewMenu->addMenu("&Layout");
    singleViewAction = layoutMenu->addAction("Single View (1x1)", this, &MainWindow::setSingleView);
    dualViewAction = layoutMenu->addAction("Dual View (1x2)", this, &MainWindow::setDualView);
    tripleViewAction = layoutMenu->addAction("Triple View (2+1)", this, &MainWindow::setTripleView);
    quadViewAction = layoutMenu->addAction("Quad View (2x2)", this, &MainWindow::setQuadView);
    viewMenu->addSeparator();
    zoomInAction = viewMenu->addAction("Zoom &In", this, &MainWindow::zoomActiveIn);
    zoomOutAction = viewMenu->addAction("Zoom &Out", this, &MainWindow::zoomActiveOut);
    resetZoomAction = viewMenu->addAction("&Reset Zoom", this, &MainWindow::resetActiveZoom);
    //areaZoomAction = viewMenu->addAction("Area &Zoom", this, &MainWindow::enableActiveAreaZoom);

    // Windowing (Brightness/Contrast) Menu Actions
    viewMenu->addSeparator();
    brightnessUpAction = viewMenu->addAction("Brightness &Up", this, &MainWindow::brightnessUp);
    brightnessUpAction->setShortcut(QKeySequence(Qt::Key_Plus));
    brightnessDownAction = viewMenu->addAction("Brightness &Down", this, &MainWindow::brightnessDown);
    brightnessDownAction->setShortcut(QKeySequence(Qt::Key_Minus));
    contrastUpAction = viewMenu->addAction("Contrast Up", this, &MainWindow::contrastUp);
    contrastUpAction->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Plus));
    contrastDownAction = viewMenu->addAction("Contrast Down", this, &MainWindow::contrastDown);
    contrastDownAction->setShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Minus));
    resetWindowingAction = viewMenu->addAction("Reset &Windowing", this, &MainWindow::resetWindowing);

    // Navigation Menu
    navigationMenu = menuBar()->addMenu("&Navigation");
    previousAction = navigationMenu->addAction("&Previous Image", this, &MainWindow::previousImage);
    previousAction->setShortcut(QKeySequence("Left"));
    nextAction = navigationMenu->addAction("&Next Image", this, &MainWindow::nextImage);
    nextAction->setShortcut(QKeySequence("Right"));

    QAction* pFrameAction = navigationMenu->addAction("Previous Frame", this, &MainWindow::previousFrame);
    QAction* nFrameAction = navigationMenu->addAction("Next Frame", this, &MainWindow::nextFrame);

    pFrameAction->setShortcut(QKeySequence("Down"));
    nFrameAction->setShortcut(QKeySequence("Up"));

    // Reconstruction Menu
    reconstructionMenu = menuBar()->addMenu("&Reconstruction");
    reconstructAction = reconstructionMenu->addAction("&3D Reconstruct", this, &MainWindow::openReconstructDialog);

    // Analysis Menu
    QMenu *analysisMenu = menuBar()->addMenu("&Analysis");
    analysisAction = analysisMenu->addAction("Analyze", this, &MainWindow::performAnalysis);
    analysisAction->setShortcut(QKeySequence("Ctrl+A"));
}

// Creates the main toolbar and adds actions.
void MainWindow::createToolBars()
{
    toolBar = addToolBar("Main Toolbar");

    // File actions
    //toolBar->addAction(openAction);
    //toolBar->addAction(openDirAction);
    //toolBar->addSeparator();

    // Navigation actions
    toolBar->addAction(previousAction);
    toolBar->addAction(nextAction);
    toolBar->addSeparator();

    // Zoom actions
    toolBar->addAction(zoomInAction);
    toolBar->addAction(zoomOutAction);
    //toolBar->addAction(areaZoomAction);
    toolBar->addAction(resetZoomAction);
    toolBar->addSeparator();

    // Windowing actions
    toolBar->addAction(brightnessUpAction);
    toolBar->addAction(brightnessDownAction);
    toolBar->addAction(contrastUpAction);
    toolBar->addAction(contrastDownAction);
    toolBar->addAction(resetWindowingAction);
    toolBar->addSeparator();

    // Analysis action
    toolBar->addAction(analysisAction);
}

// Creates the status bar at the bottom of the window.
void MainWindow::createStatusBar()
{
    statusLabel = new QLabel("Ready");
    statusBar()->addWidget(statusLabel);
    positionLabel = new QLabel("No image loaded");
    statusBar()->addPermanentWidget(positionLabel);
}

// Creates the dockable widget for analysis results.
void MainWindow::createAnalysisDock()
{
    analysisDockWidget = new QDockWidget("Analysis Results", this);
    analysisResultsList = new QListWidget;

    // Configure list for large screenshot previews
    analysisResultsList->setIconSize(QSize(280, 280));
    analysisResultsList->setSpacing(10);
    analysisResultsList->setViewMode(QListWidget::IconMode);
    analysisResultsList->setResizeMode(QListWidget::Adjust);
    analysisResultsList->setMovement(QListWidget::Static);

    analysisDockWidget->setWidget(analysisResultsList);
    addDockWidget(Qt::RightDockWidgetArea, analysisDockWidget);
    analysisDockWidget->setVisible(false); // Start hidden
    connect(analysisResultsList, &QListWidget::itemClicked, this, &MainWindow::onAnalysisResultSelected);
}

// Switches the view to the 1x1 layout.
void MainWindow::setSingleView()
{
    viewStack->setCurrentWidget(singleImageWidget);
    activeImageWidget = singleImageWidget;
    loadImagesForCurrentLayout();
}

// Switches the view to the 1x2 layout.
void MainWindow::setDualView()
{
    viewStack->setCurrentWidget(dualViewWidget);
    activeImageWidget = dualWidgets.isEmpty() ? nullptr : dualWidgets.first();
    loadImagesForCurrentLayout();
}

// Switches the view to the 2+1 layout.
void MainWindow::setTripleView()
{
    viewStack->setCurrentWidget(tripleViewWidget);
    activeImageWidget = tripleWidgets.isEmpty() ? nullptr : tripleWidgets.first();
    loadImagesForCurrentLayout();
}

// Switches the view to the 2x2 layout.
void MainWindow::setQuadView()
{
    viewStack->setCurrentWidget(quadViewWidget);
    activeImageWidget = quadWidgets.isEmpty() ? nullptr : quadWidgets.first();
    loadImagesForCurrentLayout();
}

// Loads the appropriate DICOM images into the widgets of the currently active layout.
void MainWindow::loadImagesForCurrentLayout()
{
    if (currentFileIndex < 0 || dicomFiles.isEmpty())
        return;

    QWidget *currentLayout = viewStack->currentWidget();
    analysisDockWidget->setVisible(false); // Hide analysis on layout change

    // Determine which set of widgets/readers to use
    QList<DicomImageWidget *> currentWidgets;
    QList<DicomReader *> currentReaders;
    if (currentLayout == singleImageWidget)
    {
        currentWidgets.append(singleImageWidget);
        currentReaders.append(singleDicomReader);
    }
    else if (currentLayout == dualViewWidget)
    {
        currentWidgets = dualWidgets;
        currentReaders = dualReaders;
    }
    else if (currentLayout == tripleViewWidget)
    {
        currentWidgets = tripleWidgets;
        currentReaders = tripleReaders;
    }
    else if (currentLayout == quadViewWidget)
    {
        currentWidgets = quadWidgets;
        currentReaders = quadReaders;
    }

    // Load a sequence of images starting from the currentFileIndex
    for (int i = 0; i < currentWidgets.size(); ++i)
    {
        int fileIndex = currentFileIndex + i;
        DicomImageWidget *widget = currentWidgets[i];
        DicomReader *reader = currentReaders[i];

        if (fileIndex < dicomFiles.size())
        {
            // Load the file if it exists
            QString fileName = dicomFiles[fileIndex];
            if (reader->loadFile(fileName))
            {
                widget->setImage(reader->getQImage());
                if (currentLayout == singleImageWidget) // Only show info in single view
                {
                    statusLabel->setText(QString("Loaded: %1").arg(QFileInfo(fileName).fileName()));
                    QTextEdit *pInfo = findChild<QTextEdit *>("patientInfo");
                    QTextEdit *sInfo = findChild<QTextEdit *>("studyInfo");
                    if (pInfo)
                        pInfo->setText(reader->getPatientInfo());
                    if (sInfo)
                        sInfo->setText(reader->getStudyInfo());
                }
            }
            else
            {
                widget->setImage(QImage()); // Load failed
            }
        }
        else
        {
            // No file for this panel, clear it
            reader->cleanup();
            widget->setImage(QImage());
        }
        widget->clearAnalysisRois(); // Clear old analysis boxes
    }

    if (currentLayout != singleImageWidget)
    {
        clearInfoPanel(); // Don't show info in multi-view
    }

    positionLabel->setText(QString("Image %1 of %2").arg(currentFileIndex + 1).arg(dicomFiles.size()));
}

// Clears the patient/study info panel.
void MainWindow::clearInfoPanel()
{
    QTextEdit *pInfo = findChild<QTextEdit *>("patientInfo");
    QTextEdit *sInfo = findChild<QTextEdit *>("studyInfo");
    if (pInfo)
        pInfo->clear();
    if (sInfo)
        sInfo->clear();
}

// Slot for opening a single DICOM file.
void MainWindow::openFile()
{    QString fileName = QFileDialog::getOpenFileName(
        this,
        "Open DICOM or Image",
        "",
        "DICOM Files (*.dcm *.dicom)"//;;Image Files (*.png *.jpg *.jpeg *.JPG);;All Files (*.*)"
        );
    if (!fileName.isEmpty())
    {
        dicomFiles.clear();
        dicomFiles.append(fileName);
        fileListWidget->clear();
        fileListWidget->addItem(QFileInfo(fileName).fileName());
        currentFileIndex = 0;
        loadImagesForCurrentLayout();
        updateNavigationButtons();
    }
}

// Slot for opening all DICOM files in a directory.
void MainWindow::openDirectory()
{
    QString dirPath = QFileDialog::getExistingDirectory(this, "Open Directory", "", QFileDialog::ShowDirsOnly);
    if (!dirPath.isEmpty())
    {
        QDir dir(dirPath);
        QStringList filters;
        filters << "*.dcm" << "*.dicom";
        dicomFiles = dir.entryList(filters, QDir::Files, QDir::Name);

        // Make paths absolute
        for (int i = 0; i < dicomFiles.size(); ++i)
            dicomFiles[i] = dir.absoluteFilePath(dicomFiles[i]);

        // Populate the file list widget
        fileListWidget->clear();
        for (const QString &f : dicomFiles)
            fileListWidget->addItem(QFileInfo(f).fileName());

        if (!dicomFiles.isEmpty())
        {
            currentFileIndex = 0;
            loadImagesForCurrentLayout();
            updateNavigationButtons();
        }
    }
}

// Slot to load the next image in a series.
void MainWindow::nextImage()
{
    if (currentFileIndex < dicomFiles.size() - 1)
    {
        currentFileIndex++;
        loadImagesForCurrentLayout();
        updateNavigationButtons();
        fileListWidget->setCurrentRow(currentFileIndex);
    }
}

// Slot to load the previous image in a series.
void MainWindow::previousImage()
{
    if (currentFileIndex > 0)
    {
        currentFileIndex--;
        loadImagesForCurrentLayout();
        updateNavigationButtons();
        fileListWidget->setCurrentRow(currentFileIndex);
    }
}

// Slot for when a file is clicked in the list.
void MainWindow::onFileSelected(QListWidgetItem *item)
{
    int index = fileListWidget->row(item);
    if (index < 0 || index >= dicomFiles.size())
        return;

    bool isSingleView = (viewStack->currentWidget() == singleImageWidget);

    if (isSingleView)
    {
        // In 1x1 view, clicking updates the main index and loads sequentially
        currentFileIndex = index;
        loadImagesForCurrentLayout();
        updateNavigationButtons();
    }
    else
    {
        // In multi-view, load the file ONLY into the active panel
        if (!activeImageWidget)
        {
            // If no panel is active, default to the first one
            if (viewStack->currentWidget() == dualViewWidget && !dualWidgets.isEmpty())
                activeImageWidget = dualWidgets[0];
            else if (viewStack->currentWidget() == tripleViewWidget && !tripleWidgets.isEmpty())
                activeImageWidget = tripleWidgets[0];
            else if (viewStack->currentWidget() == quadViewWidget && !quadWidgets.isEmpty())
                activeImageWidget = quadWidgets[0];
            else
                return;
        }

        // Load the selected file into the active reader/widget pair
        DicomReader *reader = widgetToReaderMap.value(activeImageWidget, nullptr);
        if (reader)
        {
            QString fileName = dicomFiles[index];
            if (reader->loadFile(fileName))
            {
                activeImageWidget->setImage(reader->getQImage());
                activeImageWidget->clearAnalysisRois();
                statusLabel->setText(QString("Loaded %1 into active panel.").arg(QFileInfo(fileName).fileName()));
            }
            else
            {
                statusLabel->setText(QString("Failed to load %1.").arg(QFileInfo(fileName).fileName()));
            }
        }
    }
}

// Enables/disables the Next/Previous navigation buttons.
void MainWindow::updateNavigationButtons()
{
    bool hasMultipleFiles = dicomFiles.size() > 1;
    previousAction->setEnabled(hasMultipleFiles && currentFileIndex > 0);
    nextAction->setEnabled(hasMultipleFiles && currentFileIndex < dicomFiles.size() - 1);

    if (!hasMultipleFiles)
    {
        positionLabel->setText("Single image");
    }
}

// Passes a zoom-in command to the currently active widget.
void MainWindow::zoomActiveIn()
{
    if (activeImageWidget)
        activeImageWidget->zoomIn(false);
}

// Passes a zoom-out command to the currently active widget.
void MainWindow::zoomActiveOut()
{
    if (activeImageWidget)
        activeImageWidget->zoomOut(false);
}

// Passes a reset-zoom command to the currently active widget.
void MainWindow::resetActiveZoom()
{
    if (activeImageWidget)
        activeImageWidget->resetZoom();
}

// Puts the active widget into "Area Zoom" mode.
void MainWindow::enableActiveAreaZoom()
{
    /*
    if (activeImageWidget)
    {
        activeImageWidget->setAreaZoomMode(true);
        statusLabel->setText("Draw a box to zoom");
    }
    */
}

// --- Windowing Slots ---

// Decreases the Window Center (makes image brighter).
void MainWindow::brightnessUp()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r)
    {
        r->adjustBrightness(-200);
        activeImageWidget->setImage(r->getQImage());
    }
}

// Increases the Window Center (makes image darker).
void MainWindow::brightnessDown()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r)
    {
        r->adjustBrightness(200);
        activeImageWidget->setImage(r->getQImage());
    }
}

// Decreases the Window Width (increases contrast).
void MainWindow::contrastUp()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r)
    {
        r->adjustContrast(-400);
        activeImageWidget->setImage(r->getQImage());
    }
}

// Increases the Window Width (decreases contrast).
void MainWindow::contrastDown()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r)
    {
        r->adjustContrast(400);
        activeImageWidget->setImage(r->getQImage());
    }
}

// Resets Window Center and Width to their original values.
void MainWindow::resetWindowing()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r)
    {
        r->resetWindowing();
        activeImageWidget->setImage(r->getQImage());
    }
}

// --- End Windowing Slots ---


// Moves to the next frame in a multi-frame DICOM (active widget).
void MainWindow::nextFrame()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r && r->getCurrentFrame() < r->getFrameCount() - 1)
    {
        r->setCurrentFrame(r->getCurrentFrame() + 1);
        activeImageWidget->setImage(r->getQImage());
    }
}

// Moves to the previous frame in a multi-frame DICOM (active widget).
void MainWindow::previousFrame()
{
    DicomReader *r = widgetToReaderMap.value(activeImageWidget);
    if (r && r->getCurrentFrame() > 0)
    {
        r->setCurrentFrame(r->getCurrentFrame() - 1);
        activeImageWidget->setImage(r->getQImage());
    }
}


// Placeholder slot
void MainWindow::updateWindowLevel(int) {}
// Placeholder slot
void MainWindow::updateZoom(int) {}

// Opens the 3D Reconstruction dialog.
void MainWindow::openReconstructDialog()
{
    ReconstructDialog d(this);
    d.exec();
}

// Runs the OpenCV anomaly detection algorithm on the active image.
void MainWindow::performAnalysis()
{
    // Check for a valid active widget and loaded image
    if (!activeImageWidget)
    {
        statusBar()->showMessage("No active image.");
        return;
    }
    DicomReader *reader = widgetToReaderMap.value(activeImageWidget);
    if (!reader || !reader->isLoaded())
    {
        statusBar()->showMessage("No image loaded in active panel.");
        return;
    }

    // Get the raw 8-bit image data for analysis
    QImage analysisImage = reader->getRawQImageForAnalysis();
    if (analysisImage.isNull())
    {
        statusBar()->showMessage("Failed to get raw image for analysis.");
        return;
    }

    // Convert to OpenCV Mat format
    cv::Mat mat = QImageToCvMat(analysisImage);
    if (mat.empty())
    {
        statusBar()->showMessage("Failed to convert image for analysis.");
        return;
    }

    // 1. Perform Morphological Top-Hat Transform
    // This finds small bright spots on a varying background.
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(21, 21));
    cv::Mat topHat;
    cv::morphologyEx(mat, topHat, cv::MORPH_TOPHAT, kernel);

    // 2. Threshold the resulting Top-Hat image
    // This isolates spots that are significantly brighter than their surroundings.
    cv::Mat thresholded;
    cv::threshold(topHat, thresholded, 50, 255, cv::THRESH_BINARY);

    // 3. Find contours (connected components) of the thresholded spots
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(thresholded, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    // Clear previous results
    brightSpotRects.clear();
    analysisResultsList->clear();
    activeImageWidget->clearAnalysisRois();
    QVector<QRect> qtRois;
    int count = 0;

    // 4. Process each found contour
    for (const auto &contour : contours)
    {
        if (cv::contourArea(contour) > 50.0) // Filter out tiny spots
        {
            // Get the bounding box of the spot
            cv::Rect rect = cv::boundingRect(contour);
            brightSpotRects.append(rect);
            qtRois.append(QRect(rect.x, rect.y, rect.width, rect.height));

            // Create a "screenshot" with padding for context
            cv::Rect pad = rect;
            int padding = 100;
            pad.x = std::max(0, pad.x - padding);
            pad.y = std::max(0, pad.y - padding);
            pad.width = std::min(analysisImage.width() - pad.x, rect.width + (padding * 2));
            pad.height = std::min(analysisImage.height() - pad.y, rect.height + (padding * 2));

            // Copy the padded area and scale it for the preview
            QImage preview = analysisImage.copy(pad.x, pad.y, pad.width, pad.height)
                                 .scaled(280, 280, Qt::KeepAspectRatio, Qt::SmoothTransformation);

            // Draw a red box on the preview image
            QPainter p(&preview);
            p.setPen(QPen(Qt::red, 3));
            QRectF relativeRect(
                (double)(rect.x - pad.x) / pad.width * preview.width(),
                (double)(rect.y - pad.y) / pad.height * preview.height(),
                (double)rect.width / pad.width * preview.width(),
                (double)rect.height / pad.height * preview.height());
            p.drawRect(relativeRect);
            p.end();

            // Add the preview to the analysis list
            QListWidgetItem *item = new QListWidgetItem(QString("Anomaly %1").arg(++count));
            item->setIcon(QIcon(QPixmap::fromImage(preview)));
            item->setData(Qt::UserRole, count - 1); // Store index
            analysisResultsList->addItem(item);
        }
    }

    // Show results
    if (count > 0)
    {
        analysisDockWidget->setVisible(true);
        activeImageWidget->setAnalysisRois(qtRois); // Draw boxes on main image
        statusBar()->showMessage(QString("Found %1 anomalies.").arg(count));
    }
    else
    {
        statusBar()->showMessage("No anomalies found.");
    }
}

// Slot for when an item in the analysis list is clicked.
void MainWindow::onAnalysisResultSelected(QListWidgetItem *item)
{
    // Get the stored index and zoom to the corresponding rectangle
    int idx = item->data(Qt::UserRole).toInt();
    if (idx >= 0 && idx < brightSpotRects.size() && activeImageWidget)
    {
        cv::Rect r = brightSpotRects[idx];
        QRect target(r.x, r.y, r.width, r.height);
        target.adjust(-30, -30, 30, 30); // Add padding
        activeImageWidget->zoomToArea(target);
    }
}

// Handles key press events for the main window.
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    bool isSingleView = (viewStack->currentWidget() == singleImageWidget);

    // In 1x1 view, Up/Down arrows scroll through the image series
    if (isSingleView)
    {
        if (event->key() == Qt::Key_Down)
        {
            nextImage();
            event->accept();
            return;
        }
        else if (event->key() == Qt::Key_Up)
        {
            previousImage();
            event->accept();
            return;
        }
    }

    // Pass all other key events to the base class (for menu shortcuts, etc.)
    QMainWindow::keyPressEvent(event);
}
