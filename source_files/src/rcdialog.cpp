#include "rcdialog.h"

ReconstructDialog::ReconstructDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("3D Reconstruction");
    resize(400, 320);

    dicomFileRadio = new QRadioButton("Single DICOM file");
    dicomFolderRadio = new QRadioButton("DICOM folder");
    imageFolderRadio = new QRadioButton("Image folder");
    dicomFolderRadio->setChecked(true);

    QVBoxLayout *radioLayout = new QVBoxLayout;
    //radioLayout->addWidget(dicomFileRadio);
    radioLayout->addWidget(dicomFolderRadio);
    radioLayout->addWidget(imageFolderRadio);

    pathEdit = new QLineEdit;
    browseButton = new QPushButton("Browse");

    QHBoxLayout *pathLayout = new QHBoxLayout;
    pathLayout->addWidget(pathEdit);
    pathLayout->addWidget(browseButton);

    QLabel *startLabel = new QLabel("Start scan index:");
    startSpinBox = new QSpinBox;
    startSpinBox->setRange(0, 9999);

    QLabel *endLabel = new QLabel("End scan index:");
    endSpinBox = new QSpinBox;
    endSpinBox->setRange(0, 9999);

    QLabel *resLabel = new QLabel("Resolution:");
    resSpinBox = new QSpinBox;
    resSpinBox->setRange(0, 9999);

    QLabel *bottomLabel = new QLabel("Bottom threshold:");
    bottomSpinBox = new QDoubleSpinBox;
    bottomSpinBox->setRange(0, 254);
    bottomSpinBox->setValue(100);

    QLabel *topLabel = new QLabel("Top threshold:");
    topSpinBox = new QDoubleSpinBox;
    topSpinBox->setRange(1, 255);
    topSpinBox->setValue(200);

    QLabel *stretchLabel = new QLabel("Stretch Factor:");
    stretchSpinBox = new QDoubleSpinBox;
    stretchSpinBox->setRange(0.01, 1000.0);
    stretchSpinBox->setValue(1.0);

    QLabel *axisLabel = new QLabel("Slice axis:");
    axisComboBox = new QComboBox;
    axisComboBox->addItem("Top to Bottom");
    axisComboBox->addItem("Front to Back");
    axisComboBox->addItem("Left to Right");

    runButton = new QPushButton("Run Reconstruction");
    cancelButton = new QPushButton("Cancel");

    QGridLayout *paramLayout = new QGridLayout;
    paramLayout->addWidget(startLabel, 0, 0);
    paramLayout->addWidget(startSpinBox, 0, 1);
    paramLayout->addWidget(endLabel, 1, 0);
    paramLayout->addWidget(endSpinBox, 1, 1);
    paramLayout->addWidget(resLabel, 2, 0);
    paramLayout->addWidget(resSpinBox, 2, 1);
    paramLayout->addWidget(bottomLabel, 3, 0);
    paramLayout->addWidget(bottomSpinBox, 3, 1);
    paramLayout->addWidget(topLabel, 4, 0);
    paramLayout->addWidget(topSpinBox, 4, 1);
    paramLayout->addWidget(stretchLabel, 5, 0);
    paramLayout->addWidget(stretchSpinBox, 5, 1);
    //paramLayout->addWidget(axisLabel, 6, 0);
    //paramLayout->addWidget(axisComboBox, 6, 1);

    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(runButton);
    buttonLayout->addWidget(cancelButton);

    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(radioLayout);
    mainLayout->addLayout(pathLayout);
    mainLayout->addSpacing(10);
    mainLayout->addLayout(paramLayout);
    mainLayout->addStretch();
    mainLayout->addLayout(buttonLayout);

    connect(browseButton, &QPushButton::clicked, this, &ReconstructDialog::onBrowseClicked);
    connect(runButton, &QPushButton::clicked, this, &ReconstructDialog::onRunClicked);
    connect(cancelButton, &QPushButton::clicked, this, &QDialog::reject);
}

void ReconstructDialog::onBrowseClicked()
{
    QString path;
    if (dicomFileRadio->isChecked()) {
        path = QFileDialog::getOpenFileName(this, "Open DICOM File", "", "DICOM (*.dcm)");
    } else {
        path = QFileDialog::getExistingDirectory(this, "Select Folder");
    }
    if (!path.isEmpty())
        pathEdit->setText(path);
}

void ReconstructDialog::onRunClicked()
{
    QString path = pathEdit->text();
    if (path.isEmpty()) {
        QMessageBox::warning(this, "Error", "Please select a file or folder.");
        return;
    }

    int startIdx = startSpinBox->value();
    int endIdx = endSpinBox->value();
    double bottomThresh = bottomSpinBox->value();
    double topThresh = topSpinBox->value();

    std::vector<cv::Mat> slices;

    if (dicomFileRadio->isChecked()) {
        slices = loadDicomSeriesFromFile(path.toStdString());
    } else if (dicomFolderRadio->isChecked()) {
        slices = loadDicomSeriesFromFolder(path.toStdString());
    } else {
        slices = loadImageFolder(path.toStdString());
    }

    if (slices.empty()) {
        QMessageBox::warning(this, "Error", "No valid images found.");
        return;
    }

    if (startIdx < 0) startIdx = 0;
    if (endIdx >= (int)slices.size()) endIdx = (int)slices.size() - 1;
    if (startIdx > endIdx) std::swap(startIdx, endIdx);

    std::vector<cv::Mat> masked;
    for (int i = startIdx; i <= endIdx; ++i) {
        cv::Mat slice = slices[i];
        cv::Mat gray, mask;
        if (slice.channels() == 3)
            cv::cvtColor(slice, gray, cv::COLOR_BGR2GRAY);
        else
            gray = slice;

        cv::inRange(gray, bottomThresh, topThresh, mask);
        masked.push_back(mask);
    }

    float factor = stretchSpinBox->value();
    cub_march(masked, factor);
    accept();
}

// ----- Mock helper functions -----

std::vector<cv::Mat> ReconstructDialog::loadDicomSeriesFromFile(const std::string &path)
{
    std::vector<cv::Mat> slices;
    cv::imreadmulti(path, slices, cv::IMREAD_ANYDEPTH);
    return slices;
}

std::vector<cv::Mat> ReconstructDialog::loadDicomSeriesFromFolder(const std::string &folder)
{
    DJDecoderRegistration::registerCodecs();
    DJLSDecoderRegistration::registerCodecs();
    std::vector<cv::Mat> slices;

    QDir dir(QString::fromStdString(folder));
    if (!dir.exists())
        return slices;

    // Filter only DICOM files
    QStringList filters;
    filters << "*.dcm" << "*.DCM";
    QFileInfoList files = dir.entryInfoList(filters, QDir::Files, QDir::Name);
    std::sort(files.begin(), files.end(), [](const QFileInfo &a, const QFileInfo &b){
        bool ok1, ok2;
        int ia = a.completeBaseName().toInt(&ok1);
        int ib = b.completeBaseName().toInt(&ok2);
        return ia < ib;
    });


    for (const QFileInfo &fileInfo : files)
    {
        QString filePath = fileInfo.absoluteFilePath();
        DicomImage dicomImage(filePath.toLocal8Bit().constData());

        if (dicomImage.getStatus() != EIS_Normal)
            continue; // skip invalid DICOMs

        dicomImage.setMinMaxWindow();
        const void *pixelData = dicomImage.getOutputData(8); // 8-bit grayscale
        if (pixelData == nullptr)
            continue;

        int width = dicomImage.getWidth();
        int height = dicomImage.getHeight();

        // Create an OpenCV Mat from raw DICOM buffer
        cv::Mat mat(height, width, CV_8UC1, (void*)pixelData);

        // Important: copy data, since DCMTK buffer is owned by DicomImage
        slices.push_back(mat.clone());
    }

    return slices;
}

std::vector<cv::Mat> ReconstructDialog::loadImageFolder(const std::string &folder)
{
    std::vector<cv::Mat> images;
    QDir dir(QString::fromStdString(folder));
    QStringList files = dir.entryList(QStringList() << "*.png" << "*.jpg" << "*.jpeg", QDir::Files);
    std::sort(files.begin(), files.end(), [](const QString &a, const QString &b){
        bool ok1, ok2;
        int ia = a.section('.',0,0).toInt(&ok1);
        int ib = b.section('.',0,0).toInt(&ok2);
        return ia < ib;
    });

    for (const QString &file : files) {
        std::string fullPath = folder + "/" + file.toStdString();
        cv::Mat img = cv::imread(fullPath, cv::IMREAD_GRAYSCALE);
        if (!img.empty()) images.push_back(img);
    }
    return images;
}

// ----- Stub marching cubes call -----
void ReconstructDialog::cub_march(const std::vector<cv::Mat> &mats, float stretch)
{
    qDebug("cub_march() called with %d slices", (int)mats.size());
    GLuint res = resSpinBox->value();
    int axis = axisComboBox->currentIndex();
    McWindow *win = new McWindow(nullptr, res, stretch, axis, mats);
    win->setAttribute(Qt::WA_DeleteOnClose);  // auto-cleanup when closed
    win->show();
}
