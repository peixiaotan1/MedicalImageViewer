#ifndef RCDIALOG_H
#define RCDIALOG_H

#include "McWindow.h"

#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmimgle/dipixel.h>
#include <dcmtk/dcmdata/dcfilefo.h>
#include <QDialog>
#include <QRadioButton>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QFileDialog>
#include <QDir>
#include <QComboBox>
#include <opencv2/opencv.hpp>
#include <vector>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <dcmtk/dcmjpeg/djdecode.h>   // JPEG support
#include <dcmtk/dcmjpeg/djencode.h>
#include <dcmtk/dcmjpeg/djutils.h>
#include <dcmtk/dcmjpls/djdecode.h>   // JPEG-LS support
#include <dcmtk/dcmjpls/djencode.h>
#include <dcmtk/dcmimage/diregist.h>

class ReconstructDialog : public QDialog {
    Q_OBJECT

public:
    explicit ReconstructDialog(QWidget *parent = nullptr);

private slots:
    void onBrowseClicked();
    void onRunClicked();

private:
    QRadioButton *dicomFileRadio;
    QRadioButton *dicomFolderRadio;
    QRadioButton *imageFolderRadio;

    QLineEdit *pathEdit;
    QPushButton *browseButton;

    QSpinBox *startSpinBox;
    QSpinBox *endSpinBox;
    QSpinBox *resSpinBox;
    QDoubleSpinBox *bottomSpinBox;
    QDoubleSpinBox *topSpinBox;
    QDoubleSpinBox *stretchSpinBox;
    QComboBox *axisComboBox;


    QPushButton *runButton;
    QPushButton *cancelButton;

    std::vector<cv::Mat> loadDicomSeriesFromFile(const std::string &path);
    std::vector<cv::Mat> loadDicomSeriesFromFolder(const std::string &folder);
    std::vector<cv::Mat> loadImageFolder(const std::string &folder);
    void cub_march(const std::vector<cv::Mat> &mats, float stretch);
};

#endif // RCDIALOG_H
