#include <QApplication>
#include "MainWindow.h"
#include <dcmtk/dcmjpeg/djdecode.h>
#include <dcmtk/dcmdata/dcrledrg.h>
#include <dcmtk/dcmjpls/djdecode.h>

// Main entry point for the application.
int main(int argc, char *argv[])
{

    // Register all necessary DCMTK decompression codecs
    // This allows the program to open compressed DICOM files.
    DJDecoderRegistration::registerCodecs();
    DcmRLEDecoderRegistration::registerCodecs();
    DJLSDecoderRegistration::registerCodecs();

    // Create the main Qt application instance.
    QApplication app(argc, argv);

    // Set application metadata.
    app.setApplicationName("Medical Image Viewer");
    app.setApplicationVersion("1.0");
    app.setOrganizationName("Team Devang");

    // Create and show the main window.
    MainWindow window;
    window.show();

    // Start the application's event loop.
    return app.exec();
}