
#ifndef DICOMREADER_H
#define DICOMREADER_H

#include <QImage>
#include <QString>
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmimgle/dcmimage.h>

#include <dcmtk/dcmjpeg/djdecode.h> // JPEG support
#include <dcmtk/dcmjpeg/djencode.h>
#include <dcmtk/dcmjpeg/djutils.h>
#include <dcmtk/dcmjpls/djdecode.h> // JPEG-LS support
#include <dcmtk/dcmjpls/djencode.h>
#include <dcmtk/dcmimage/diregist.h> // Image support
class DicomReader
{
public:
    DicomReader();
    ~DicomReader();

    bool loadFile(const QString &filename);
    bool isLoaded() const { return dicomImage != nullptr && dicomImage->getStatus() == EIS_Normal; }
    void cleanup();

    QImage getQImage();
    QImage getRawQImageForAnalysis();

    QString getPatientInfo();
    QString getStudyInfo();
    int getWidth() const { return width; }
    int getHeight() const { return height; }
    int getCurrentFrame() const { return currentFrame; }
    int getFrameCount() const { return frameCount; }
    void setCurrentFrame(int frame);

    // --- Windowing Controls ---
    void adjustBrightness(int delta);
    void adjustContrast(int delta);
    void resetWindowing();
    int getCurrentBrightness() const { return currentBrightnessOffset; }

private:
    DicomImage *dicomImage;
    int width;
    int height;
    QImage qtImage;
    QString currentFilename;
    int currentFrame;
    int frameCount;

    // --- Windowing Properties ---
    int currentBrightnessOffset; // User's adjustment to window center
    int currentContrastOffset;   // User's adjustment to window width
    double originalWindowCenter;
    double originalWindowWidth;

    QString getDicomTag(const DcmDataset &dataset, const DcmTagKey &tag);
    void updateImage();
};

#endif // DICOMREADER_H