#include "DicomReader.h"
#include <dcmtk/dcmdata/dcdeftag.h>
#include <dcmtk/dcmimgle/dipixel.h>
#include <dcmtk/dcmdata/dcfilefo.h>

// Constructor: Initializes all member variables to default values.
DicomReader::DicomReader()
    : dicomImage(nullptr), width(0), height(0),
      currentBrightnessOffset(0), currentContrastOffset(0),
      originalWindowCenter(0), originalWindowWidth(0),
      currentFrame(0), frameCount(1)
{
}

// Destructor: Calls the cleanup function to free resources.
DicomReader::~DicomReader()
{
    cleanup();
}

// Frees the DicomImage object and resets all member variables.
void DicomReader::cleanup()
{
    if (dicomImage)
    {
        delete dicomImage;
        dicomImage = nullptr;
    }
    width = 0;
    height = 0;
    currentFrame = 0;
    frameCount = 1;
    currentFilename.clear();
    qtImage = QImage();
}

// Loads a new DICOM file from the given filename.
bool DicomReader::loadFile(const QString &filename)
{
    // Clear any previous image data
    cleanup();
    currentFilename = filename;

    // Try to load the file using DCMTK's DicomImage
    dicomImage = new DicomImage(filename.toLocal8Bit().constData());
    if (dicomImage == nullptr || dicomImage->getStatus() != EIS_Normal)
    {
        cleanup(); // Failed to load, clean up
        return false;
    }

    // Store basic image properties
    width = dicomImage->getWidth();
    height = dicomImage->getHeight();
    frameCount = dicomImage->getFrameCount();
    currentFrame = 0;

    // Get the default window center/width from the file
    if (!dicomImage->getWindow(originalWindowCenter, originalWindowWidth))
    {
        // If no window is present, calculate min/max as a fallback
        dicomImage->setMinMaxWindow();
        if (!dicomImage->getWindow(originalWindowCenter, originalWindowWidth))
        {
            // If still no window, use a hardcoded default
            originalWindowCenter = 128;
            originalWindowWidth = 256;
        }
    }

    // Reset user adjustments for brightness/contrast
    currentBrightnessOffset = 0;
    currentContrastOffset = 0;

    // Generate the initial 8-bit QImage
    updateImage();

    return !qtImage.isNull();
}

// Sets the current frame for multi-frame images.
void DicomReader::setCurrentFrame(int frame)
{
    if (!dicomImage || frame < 0 || frame >= frameCount)
        return;

    currentFrame = frame;
    updateImage(); // Regenerate the QImage for the new frame
}

// Returns the cached QImage (with user windowing applied).
QImage DicomReader::getQImage()
{
    return qtImage;
}

// Returns a raw 8-bit QImage based on the *original* windowing.
// This is used for OpenCV analysis to get consistent results.
QImage DicomReader::getRawQImageForAnalysis()
{
    if (!dicomImage)
        return QImage();

    // Temporarily save the user's current window settings
    double oldCenter, oldWidth;
    dicomImage->getWindow(oldCenter, oldWidth);

    // Apply the original, unmodified window settings for analysis
    dicomImage->setWindow(originalWindowCenter, originalWindowWidth);

    // Get the 8-bit pixel data with this default window
    const void *pixelData = dicomImage->getOutputData(8, currentFrame);
    QImage analysisImage;
    if (pixelData)
    {
        analysisImage = QImage(static_cast<const uchar *>(pixelData),
                               width, height, width, QImage::Format_Grayscale8)
                            .copy();
    }

    // Restore the user's window settings
    dicomImage->setWindow(oldCenter, oldWidth);

    return analysisImage;
}

// Helper function to extract a string value from a DICOM tag.
QString DicomReader::getDicomTag(const DcmDataset &dataset, const DcmTagKey &tag)
{
    const char *value = nullptr;
    // We need a non-const dataset to call findAndGetString
    DcmDataset &nonConstDataset = const_cast<DcmDataset &>(dataset);

    if (nonConstDataset.findAndGetString(tag, value).good() && value)
    {
        return QString::fromLatin1(value).trimmed();
    }
    return QString("N/A");
}

// Extracts and formats key patient information from the file.
QString DicomReader::getPatientInfo()
{
    if (currentFilename.isEmpty())
        return "No file loaded";

    // This requires re-reading the file to access the raw dataset
    DcmFileFormat fileformat;
    if (fileformat.loadFile(currentFilename.toLocal8Bit().constData()).bad())
    {
        return "Error reading file";
    }
    DcmDataset *dataset = fileformat.getDataset();
    if (!dataset)
        return "No dataset in file";

    // Build the info string
    QString info;
    info += "Name: " + getDicomTag(*dataset, DCM_PatientName) + "\n";
    info += "ID: " + getDicomTag(*dataset, DCM_PatientID) + "\n";
    info += "Birth Date: " + getDicomTag(*dataset, DCM_PatientBirthDate) + "\n";
    info += "Sex: " + getDicomTag(*dataset, DCM_PatientSex);
    return info;
}

// Extracts and formats key study information from the file.
QString DicomReader::getStudyInfo()
{
    if (currentFilename.isEmpty())
        return "No file loaded";

    // This requires re-reading the file to access the raw dataset
    DcmFileFormat fileformat;
    if (fileformat.loadFile(currentFilename.toLocal8Bit().constData()).bad())
    {
        return "Error reading file";
    }
    DcmDataset *dataset = fileformat.getDataset();
    if (!dataset)
        return "No dataset in file";

    // Build the info string
    QString info;
    info += "Study Date: " + getDicomTag(*dataset, DCM_StudyDate) + "\n";
    info += "Study Time: " + getDicomTag(*dataset, DCM_StudyTime) + "\n";
    info += "Description: " + getDicomTag(*dataset, DCM_StudyDescription) + "\n";
    info += "Modality: " + getDicomTag(*dataset, DCM_Modality);
    return info;
}

// Regenerates the internal QImage based on current window/level/frame.
void DicomReader::updateImage()
{
    if (!dicomImage)
        return;

    // Calculate the new window center and width based on user adjustments
    double adjustedCenter = originalWindowCenter + currentBrightnessOffset;
    double adjustedWidth = originalWindowWidth + currentContrastOffset;

    // Apply the new window, ensuring width is at least 1
    dicomImage->setWindow(adjustedCenter, qMax(1.0, adjustedWidth));

    // Get the 8-bit pixel data and cache it as a QImage
    const void *pixelData = dicomImage->getOutputData(8, currentFrame);
    if (pixelData)
    {
        qtImage = QImage(static_cast<const uchar *>(pixelData),
                         width, height, width, QImage::Format_Grayscale8)
                      .copy();
    }
    else
    {
        qtImage = QImage(); // Set to null image if data fails
    }
}

// Adjusts the brightness (window center) by a delta.
void DicomReader::adjustBrightness(int delta)
{
    if (!dicomImage)
        return;

    currentBrightnessOffset += delta;
    updateImage();
}

// Adjusts the contrast (window width) by a delta.
void DicomReader::adjustContrast(int delta)
{
    if (!dicomImage)
        return;

    currentContrastOffset += delta;
    updateImage();
}

// Resets brightness and contrast to their original values.
void DicomReader::resetWindowing()
{
    if (!dicomImage)
        return;

    currentBrightnessOffset = 0;
    currentContrastOffset = 0;
    updateImage();
}