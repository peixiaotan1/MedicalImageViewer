# MedicalImageViewer 
![MIV logo: a brain surrounded by squares](logo.png)

This application (hereafter referred to as MIV) allows a user to view DICOM image files, which are a common format for medical scan results, including x-rays, MRIs, and CT scans, among others.  
MIV also has functionality for image processing on DICOM files. It comes with a 3D reconstruction tool that uses the marching cubes algorithm to display a rotatable model of the contents of the DICOM file, along with a variety of other functions such as changing zoom, brightness, and contrast to help analyze the images.   
## Install
MIV depends on the QT and DCMTK libraries for its functionality, and CMake for building. It is available on all major operating systems, and install instructions are below. 

To start, clone this repo using:  
    $ git clone https://github.com/utk-cs340-fall25/MedicalImageViewer.git

Note: [repo_directory] is used to refer to the directory into which the project repository is cloned
### Linux (Ubuntu/Debian)
    Install dependencies:  
        $ sudo apt install cmake qt6-base-dev libdcmtk-dev  
    Build:
        $ cd [repo_directory]/MedicalImageViewer/source_files   
        $ mkdir build && cd build  
        $ cmake ..  
        $ cmake --build .  
        $ ./MedicalImageViewer  
### Windows
    Install dependencies:
        Step 1: Install Visual Studio 2022
            - Download from https://visualstudio.microsoft.com/downloads/
            - Install Visual Studio Community 2022 (free)
            - Select "Desktop development with C++" workload
            - Make sure to include MSVC v143 compiler tools

        Step 2: Install Qt6
            - Visit https://www.qt.io/download-qt-installer
            - Download Qt Online Installer
            - During installation select:
              * Qt 6.x.x
              * MSVC 2022 64-bit
              * Qt Creator (optional)
            - Install to default path C:\Qt

        Step 3: Install CMake
            - Visit https://cmake.org/download/
            - Download Windows x64 Installer
            - During installation select "Add CMake to system PATH"

        Step 4: Install vcpkg and DCMTK
            Open Developer Command Prompt for VS 2022 and run:

            # Clone vcpkg repository
            $ git clone https://github.com/Microsoft/vcpkg.git
            $ cd vcpkg

            # Bootstrap vcpkg
            $ .\bootstrap-vcpkg.bat

            # Integrate with Visual Studio (recommended)
            $ .\vcpkg integrate install

            # Install DCMTK (64-bit version)
            $ .\vcpkg install dcmtk:x64-windows

            # Verify installation
            $ .\vcpkg list
    Build:
        $ cd [repo_directory]/MedicalImageViewer/source_files 
        $ mkdir build
        $ cd build
        $ cmake .. -G "Visual Studio 17 2022" -A x64 ^
            -DCMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2022_64" ^
            -DCMAKE_TOOLCHAIN_FILE=C:/vcpkg/scripts/buildsystems/vcpkg.cmake
        $ cmake --build . --config Release
        $ Release\MedicalImageViewer.exe
    
### Mac
    Install homebrew package manager:  
        [instructions here](https://brew.sh/)  
    Install dependencies:  
        $ brew install cmake qt6 dcmtk  
    Build:  
        $ cd [repo_directory]/MedicalImageViewer/source_files  
        $ mkdir build && cd build  
        $ cmake ..  
        $ cmake --build .  
        $ ./MedicalImageViewer  
        
### How to Use
- Use the open file button to open a file explorer dialog. Here you can navigate to and open a DICOM format image (.dcm, .DCM, .DICOM)  
- Use the viewer window to explore the image. You can use the trackpad or a mouse to zoom in and out, or use the zoom in and zoom out buttons to do the same. 
- Use the up and down arrow keys to switch between frames of a DICOM image
- For 3D reconstructions, click the reconstruction button in the top menu. In the popup menu, choose a folder of images to use for the reconstruction. Fill in configuration values to adjust the appearance of the final model, and click OK. The model will appear in a new window.

### Credit
Developers:
Elias Tessema - cx-22  
Audrey Domitrovic - adomitro  
Devang Gupta - kbc177  
Xiaopei Tan - peixiaotan1  
Justin Wiseman - aR3V3NGE  

Makes use of a modified version of Dr. Klaus Miltenberger's QT/OpenGL Marching Cubes implementation, found here: https://paulbourke.net/geometry/polygonise/  
QT is licensed under LGPL with some parts under GPLv3. Details can be found here: https://www.qt.io/licensing/open-source-lgpl-obligations#lgpl  
DCMTK's copyright information can be found here: https://support.dcmtk.org/docs/file_copyright.html  
