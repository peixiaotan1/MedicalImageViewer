/*
 * marching_cubes.cpp
 *  MC Algorithm implemented by Paul Bourke wiki contribution
 *  Qt-Adaption Created on: 15.07.2009
 *      Author: manitoo
 */

#include "marching_cubes.h"
#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QMouseEvent>
#include <QTimerEvent>
#include <QVector>
#include <QMatrix4x4>
#include <cmath>
#include <complex>
#include <iostream>
//#ifndef Q_OS_WIN
//#include <OpenGL/gl.h>
//#include <OpenGL/glu.h>
//#else
//#include "gl/GL.h"
//#include "gl/GLU.h"
//#endif

GL_Widget::GL_Widget(QWidget *parent, GLuint resolution, float stretch, int axis, const std::vector<cv::Mat> &mats) : QOpenGLWidget(parent)
{
    volume = mats;
    stretchFactor   = stretch;
    axisHint = axis;
    //Rendering Context
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setSwapBehavior(QSurfaceFormat::DoubleBuffer);
    format.setProfile(QSurfaceFormat::CompatibilityProfile); // <- Important for legacy GL
    QSurfaceFormat::setDefaultFormat(format);

    //Initialize Control Variables
    LEVEL_SET_TYPE      = 1;
    PARTITION_MODE      = 1;
    POLYGON_MODE        = 1;
    PROJECTION_MODE     = 2;
    BLENDING_MODE       = 2;

    //Computational Variables
    iDataSetSize    = resolution;
    fStepSize       = 1.0/iDataSetSize;

    //Wheel Scaling
    currentScaling  = 2.0;
    ZoomFactor      = 0.7;

    //Mouse Move Rotations
    rotX			= 0;
    rotY			= 0;
    rotZ			= 0;

    //Timer Animation
    timerId			= 0;
    t 				= 0.0;

    /*
    vec.append("Electrostatic Dodecahedron Potential");
    vec.append("Toroidal Surface (phantasy!)");
    vec.append("Double Torus  +x^8 -2 x^6 +x^4 +2(x^4 y^2) -2(x^2 y^2) +y^4 +z^2 = c");
    vec.append("Chmutov Surface 1");
    vec.append("Chmutov Surface 2");
    vec.append("Klein Bottle  (selfintersecting R^3 embedding)");
    vec.append("Unnormalized Hydrogen Superposition State |psi(r,theta,phi)(n=4 l=3 m=0)+psi(r,theta,phi)(n=5 l=4 m=0)|^2");
    vec.append("Minkowski Space  (isotrope lightcone, time-/spacelike subsets)");
    */
}

GL_Widget::~GL_Widget() { }

/* --- Reimplemented virtual QGLWidget-Function --- */
void GL_Widget::initializeGL()
{
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    /* ------ Lights ------ */
    //Light Point Source
    GLfloat light1_position[]   = {+1.0,+2.0,+5.0, 1.0};
    GLfloat light1_ambient[]    = { 0.8, 0.8, 0.0, 0.1};
    GLfloat light1_diffuse[]    = { 0.2, 0.4, 1.0, 0.1};
    GLfloat light1_specular[]   = {+1.0,+1.0,+1.0, 0.1};

    glLightfv(GL_LIGHT1, GL_POSITION, light1_position);
    glLightfv(GL_LIGHT1, GL_AMBIENT, light1_ambient);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1_diffuse);
    glLightfv(GL_LIGHT1, GL_SPECULAR, light1_specular);

    //Material
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 120.0);

    //Shading
    glShadeModel(GL_SMOOTH);

    //Blending  Enabled/Disabled in virtual paintGL()
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);

    //Enable Lighting
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT1);

    glEnable(GL_COLOR_MATERIAL);

    glEnable(GL_NORMALIZE);
    glEnable(GL_DEPTH_TEST);


    /* ------ Generate Display Lists ------ */

    //Potential Function
    Dodecahedron = glGenLists(1);
    glNewList(Dodecahedron,GL_COMPILE);
    glPointSize(4.0);
    glColor4f(0.5,0.5,0.5,1.0);
    //Vertices
    glBegin(GL_POINTS);
    for(size_t i = 0; i < sizeof(D)/sizeof(D[0]); i++)
    {
        glVertex3f(D[i][0]+0.5,D[i][1]+0.5,D[i][2]+0.5);
    }
    glEnd();
    //Edges
    glBegin(GL_LINE_LOOP);
    for(size_t i = 0; i < sizeof(faces)/sizeof(faces[0]); i++)
    {
        glVertex3f(D[faces[i][0]][0]+0.5, D[faces[i][0]][1]+0.5, D[faces[i][0]][2]+0.5);
        glVertex3f(D[faces[i][1]][0]+0.5, D[faces[i][1]][1]+0.5, D[faces[i][1]][2]+0.5);
        glVertex3f(D[faces[i][2]][0]+0.5, D[faces[i][2]][1]+0.5, D[faces[i][2]][2]+0.5);
        glVertex3f(D[faces[i][3]][0]+0.5, D[faces[i][3]][1]+0.5, D[faces[i][3]][2]+0.5);
        glVertex3f(D[faces[i][4]][0]+0.5, D[faces[i][4]][1]+0.5, D[faces[i][4]][2]+0.5);
    }
    glEnd();

    glEndList();

    Level_Set_11 = glGenLists(1);
    glNewList(Level_Set_11,GL_COMPILE);
    glBegin(GL_TRIANGLES);
    vMarchingCubes(1, 1);
    glEnd();
    glEndList();

    Level_Set_12 = glGenLists(1);
    glNewList(Level_Set_12,GL_COMPILE);
    glBegin(GL_TRIANGLES);
    vMarchingCubes(1, 2);
    glEnd();
    glEndList();
}

void GL_Widget::resizeGL(GLsizei w, GLsizei h)
{
    GLfloat fAspect = GLfloat(w) / GLfloat(h);
    GLfloat fovy = 110.0f * 3.14159f / 180.0f; // convert degrees to radians
    GLfloat zNear = 0.25f;
    GLfloat zFar = 800.0f;
    GLfloat f = 1.0f / tan(fovy / 2.0f);

    GLfloat perspective[16] = { 0 };
    perspective[0] = f / fAspect;
    perspective[5] = f;
    perspective[10] = (zFar + zNear) / (zNear - zFar);
    perspective[11] = -1.0f;
    perspective[14] = (2.0f * zFar * zNear) / (zNear - zFar);

    glMultMatrixf(perspective); // apply matrix
    glTranslatef(0.0f, 0.0f, -1.4f);
}


/* --- Reimplemented virtual QGLWidget-Function --- */
void GL_Widget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    resizeGL(width(),height());
    glLoadIdentity();

    if (axisHint == 0){
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    } else if (axisHint == 1){
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    } else if (axisHint == 2){
        glRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    }

    //Mouse Move Rotations
    glRotatef(rotX,-1.0,0.0,0.0);
    glRotatef(rotY,0.0,1.0,0.0);
    //glRotatef(rotZ,0.0,0.0,-1.0);

    axes(1.25, 1.1, 1.25, 0.0, 1.0, 0.0);

    //Wheel Scaling
    glScalef(currentScaling,currentScaling,currentScaling);
    glScalef(1.0f, 1.0f, stretchFactor);

    //Timer Animation
    GLfloat timerScaling = 0.5+pow(cos(0.025*t),2);
    glScalef(timerScaling,timerScaling,timerScaling);
    glRotatef(t,1,1,1);

    axes(0.7, 0.7, 0.7, 1.0, 1.0, 0.0);

    glTranslatef(0, 0, 0);

    //Select Polygon Mode
    switch ( POLYGON_MODE )
    {	case 1: { glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); break; }
    case 2: { glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); break; }
    default:	break;
    }

    //Select Blending Mode
    switch ( BLENDING_MODE )
    {	case 1: { glEnable(GL_BLEND); break; }
    case 2: { glDisable(GL_BLEND); break; }
    default:	break;
    }

    glPushMatrix();
    glTranslatef(-0.5f, -0.5f, -0.5f);

    //Select & Show Display Lists
    //*
    if (LEVEL_SET_TYPE == 1 && PARTITION_MODE == 1) { glCallList(Level_Set_11); }
    if (LEVEL_SET_TYPE == 2 && PARTITION_MODE == 1) { glCallList(Level_Set_21); }
    if (LEVEL_SET_TYPE == 3 && PARTITION_MODE == 1) { glCallList(Level_Set_31); }
    if (LEVEL_SET_TYPE == 4 && PARTITION_MODE == 1) { glCallList(Level_Set_41); }
    if (LEVEL_SET_TYPE == 5 && PARTITION_MODE == 1) { glCallList(Level_Set_51); }
    if (LEVEL_SET_TYPE == 6 && PARTITION_MODE == 1) { glCallList(Level_Set_61); }
    if (LEVEL_SET_TYPE == 7 && PARTITION_MODE == 1) { glCallList(Level_Set_71); }
    if (LEVEL_SET_TYPE == 8 && PARTITION_MODE == 1) { glCallList(Level_Set_81); }

    if (LEVEL_SET_TYPE == 1 && PARTITION_MODE == 2) { glCallList(Level_Set_12); }
    if (LEVEL_SET_TYPE == 2 && PARTITION_MODE == 2) { glCallList(Level_Set_22); }
    if (LEVEL_SET_TYPE == 3 && PARTITION_MODE == 2) { glCallList(Level_Set_32); }
    if (LEVEL_SET_TYPE == 4 && PARTITION_MODE == 2) { glCallList(Level_Set_42); }
    if (LEVEL_SET_TYPE == 5 && PARTITION_MODE == 2) { glCallList(Level_Set_52); }
    if (LEVEL_SET_TYPE == 6 && PARTITION_MODE == 2) { glCallList(Level_Set_62); }
    if (LEVEL_SET_TYPE == 7 && PARTITION_MODE == 2) { glCallList(Level_Set_72); }
    if (LEVEL_SET_TYPE == 8 && PARTITION_MODE == 2) { glCallList(Level_Set_82); }
    //*/

}

//Slot-Functions
void GL_Widget::Level_Set_Type(GLuint levs)     {LEVEL_SET_TYPE     = levs; update();}
void GL_Widget::Partition_Mode(GLuint part)     {PARTITION_MODE     = part; update();}
void GL_Widget::Polygon_Mode(GLuint polg)       {POLYGON_MODE       = polg; update();}
//void GL_Widget::Projection_Mode(GLuint proj)    {PROJECTION_MODE    = proj; update();}
void GL_Widget::Blending_Mode(GLuint bldg)      {BLENDING_MODE      = bldg; update();}

//Timer
void GL_Widget::timerEvent(QTimerEvent *event) {if(event->timerId() == timerId) {t += 0.25; update();}}


/*
//Mouse Handlers
void GL_Widget::mouseDoubleClickEvent(QMouseEvent *event)
{   if (event->button() != Qt::LeftButton )	return;
    if( timerId == 0)	{timerId = startTimer(10);}
    else 		{killTimer(timerId); timerId = 0;}
}
*/

void GL_Widget::mousePressEvent(QMouseEvent *event) {lastPos = event->pos();}

void GL_Widget::mouseMoveEvent(QMouseEvent *event)
{   GLdouble DX = GLdouble(event->x()-lastPos.x())/width();
    GLdouble DY = GLdouble(event->y()-lastPos.y())/height();
    if (event->buttons() & Qt::LeftButton)  {rotX += 180*DY; rotY += 180*DX; update();}
    else
        if (event->buttons() & Qt::RightButton) {rotX += 180*DY; rotZ += 180*DX; update();}
    lastPos = event->pos();
}

void GL_Widget::wheelEvent(QWheelEvent *event)
{
    // angleDelta() returns a QPoint, vertical scroll is y()
    int numDegrees = event->angleDelta().y() / 8; // 1 step = 8 degrees
    double numSteps = numDegrees / 15.0;          // 15 degrees per step is standard
    zoom(pow(ZoomFactor, numSteps));
}

void GL_Widget::zoom(double zoomFactor) {currentScaling *= zoomFactor; update();}

GLvoid GL_Widget::vMarchingCubes(GLint levelset, GLint partition)
{
    GLfloat fTv;    //Targetvalue
    //Select Level-Set-Function
    fSample = &GL_Widget::fSampleBigTest; fTv = 0.5;

    const int size = 64;
    const int layers = 64;


    //Select Partition Mode
    switch ( partition )
    {
    case 1: { vMarchCube = &GL_Widget::vMarchCube1; break;}
    //case 2: { vMarchCube = &GL_Widget::vMarchCube2; break;}
    default:    break;
    }

    //Start Computation
    for(GLint iX = 0; iX < iDataSetSize; iX++){
        for(GLint iY = 0; iY < iDataSetSize; iY++){
            for(GLint iZ = 0; iZ < iDataSetSize; iZ++)
            {
                (this->*vMarchCube)(iX*fStepSize, iY*fStepSize, iZ*fStepSize, fStepSize, fTv);
            }
        }
    }
}


/*
fGetOffset finds the approximate point of intersection of the surface
between two points with the values fValue1 and fValue2
*/
GLfloat GL_Widget::fGetOffset(const GLfloat &fValue1, const GLfloat &fValue2, const GLfloat &fValueDesired)
{
    GLdouble fDelta = fValue2 - fValue1;
    if(fDelta == 0.0) { return 0.5; }
    return (fValueDesired - fValue1)/fDelta;
}

//vGetColor generates a color from a given position and normal of a point
GLvoid GL_Widget::vGetColor(GLvector &rfColor, GLvector &rfPosition, GLvector &rfNormal)
{
    GLfloat fX = rfNormal.fX;
    GLfloat fY = rfNormal.fY;
    GLfloat fZ = rfNormal.fZ;
    rfColor.fX = (fX > 0.0 ? fX : 0.0) + (fY < 0.0 ? -0.5*fY : 0.0) + (fZ < 0.0 ? -0.5*fZ : 0.0);
    rfColor.fY = (fY > 0.0 ? fY : 0.0) + (fZ < 0.0 ? -0.5*fZ : 0.0) + (fX < 0.0 ? -0.5*fX : 0.0);
    rfColor.fZ = (fZ > 0.0 ? fZ : 0.0) + (fX < 0.0 ? -0.5*fX : 0.0) + (fY < 0.0 ? -0.5*fY : 0.0);
}

GLvoid GL_Widget::vNormalizeVector(GLvector &rfVectorResult, GLvector &rfVectorSource)
{
    GLfloat fOldLength;
    GLfloat fScale;

    fOldLength = sqrt( (rfVectorSource.fX * rfVectorSource.fX) +
                      (rfVectorSource.fY * rfVectorSource.fY) +
                      (rfVectorSource.fZ * rfVectorSource.fZ) );

    if(fOldLength == 0.0)
    {
        rfVectorResult.fX = rfVectorSource.fX;
        rfVectorResult.fY = rfVectorSource.fY;
        rfVectorResult.fZ = rfVectorSource.fZ;
    }
    else
    {
        fScale = 1.0/fOldLength;
        rfVectorResult.fX = rfVectorSource.fX*fScale;
        rfVectorResult.fY = rfVectorSource.fY*fScale;
        rfVectorResult.fZ = rfVectorSource.fZ*fScale;
    }
}

void GL_Widget::axes(const GLfloat& x, const GLfloat& y, const GLfloat& z, const GLfloat& red, const GLfloat& green, const GLfloat& blue) const
{ glDisable(GL_LIGHTING);
    glColor3f(red,green,blue);
    glLineWidth(1);
    glBegin(GL_LINES);
    glVertex3f(-x,0.0,0.0); glVertex3f( x,0.0,0.0);
    glVertex3f(0.0,-y,0.0); glVertex3f(0.0, y,0.0);
    glVertex3f(0.0,0.0,-z); glVertex3f(0.0,0.0, z);
    glEnd();
    glEnable(GL_LIGHTING);
}


/* ------------------- Sample Level-Set Functions ------------------- */



GLfloat GL_Widget::fSampleCube(const GLfloat &fX, const GLfloat &fY, const GLfloat &fZ)
{
    // Interpolate into 3D grid
    const int w = cubeVolume[0].cols;
    const int h = cubeVolume[0].rows;
    const int d = (int)cubeVolume.size();

    int ix = std::clamp((int)(fX * w), 0, w - 1);
    int iy = std::clamp((int)(fY * h), 0, h - 1);
    int iz = std::clamp((int)(fZ * d), 0, d - 1);

    uchar val = cubeVolume[iz].at<uchar>(iy, ix);
    return val / 255.0f;
}


GLfloat GL_Widget::fSampleBigTest(const GLfloat &fX, const GLfloat &fY, const GLfloat &fZ)
{
    int height = volume[0].rows;
    int width  = volume[0].cols;
    int depth = static_cast<int>(volume.size());

    int x = std::clamp((int)(fX * width), 0, width - 1);
    int y = std::clamp((int)(fY * height), 0, height - 1);
    int z = std::clamp((int)(fZ * depth), 0, depth - 1);

    uchar value = volume[z].at<uchar>(y, x);

    return value / 255.0;
}


//vGetNormal() finds the gradient of the scalar field at a point
//This gradient can be used as a very accurate vertx normal for lighting calculations
GLvoid GL_Widget::vGetNormal(GLvector &rfNormal, const GLfloat &fX, const GLfloat &fY, const GLfloat &fZ)
{
    rfNormal.fX = (this->*fSample)(fX-0.01, fY, fZ) - (this->*fSample)(fX+0.01, fY, fZ);
    rfNormal.fY = (this->*fSample)(fX, fY-0.01, fZ) - (this->*fSample)(fX, fY+0.01, fZ);
    rfNormal.fZ = (this->*fSample)(fX, fY, fZ-0.01) - (this->*fSample)(fX, fY, fZ+0.01);
    vNormalizeVector(rfNormal, rfNormal);
}

//vMarchCube1 performs the Marching Cubes algorithm on a single cube
GLvoid GL_Widget::vMarchCube1(const GLfloat &fX, const GLfloat &fY, const GLfloat &fZ, const GLfloat &fScale, const GLfloat &fTv)
{
    GLint iCorner, iVertex, iVertexTest, iEdge, iTriangle, iFlagIndex, iEdgeFlags;
    GLfloat fOffset;
    GLvector sColor;
    GLfloat afCubeValue[8];
    GLvector asEdgeVertex[12];
    GLvector asEdgeNorm[12];

    //Make a local copy of the values at the cube's corners
    for(iVertex = 0; iVertex < 8; iVertex++)
    {
        afCubeValue[iVertex] = (this->*fSample)(fX + a2fVertexOffset[iVertex][0]*fScale,fY + a2fVertexOffset[iVertex][1]*fScale,fZ + a2fVertexOffset[iVertex][2]*fScale);
    }

    //Find which vertices are inside of the surface and which are outside
    iFlagIndex = 0;
    for(iVertexTest = 0; iVertexTest < 8; iVertexTest++)
    {
        if(afCubeValue[iVertexTest] <= fTv)     iFlagIndex |= 1<<iVertexTest;
    }

    //Find which edges are intersected by the surface
    iEdgeFlags = aiCubeEdgeFlags[iFlagIndex];

    //If the cube is entirely inside or outside of the surface, then there will be no intersections
    if(iEdgeFlags == 0)
    {
        return;
    }

    //Find the point of intersection of the surface with each edge
    //Then find the normal to the surface at those points
    for(iEdge = 0; iEdge < 12; iEdge++)
    {
        //if there is an intersection on this edge
        if(iEdgeFlags & (1<<iEdge))
        {
            fOffset = fGetOffset(afCubeValue[ a2iEdgeConnection[iEdge][0] ],afCubeValue[ a2iEdgeConnection[iEdge][1] ], fTv);

            asEdgeVertex[iEdge].fX = fX + (a2fVertexOffset[ a2iEdgeConnection[iEdge][0] ][0]  +  fOffset * a2fEdgeDirection[iEdge][0]) * fScale;
            asEdgeVertex[iEdge].fY = fY + (a2fVertexOffset[ a2iEdgeConnection[iEdge][0] ][1]  +  fOffset * a2fEdgeDirection[iEdge][1]) * fScale;
            asEdgeVertex[iEdge].fZ = fZ + (a2fVertexOffset[ a2iEdgeConnection[iEdge][0] ][2]  +  fOffset * a2fEdgeDirection[iEdge][2]) * fScale;

            vGetNormal(asEdgeNorm[iEdge], asEdgeVertex[iEdge].fX, asEdgeVertex[iEdge].fY, asEdgeVertex[iEdge].fZ);
        }
    }


    //Draw the triangles that were found.  There can be up to five per cube
    for(iTriangle = 0; iTriangle < 5; iTriangle++)
    {
        if(a2iTriangleConnectionTable[iFlagIndex][3*iTriangle] < 0) break;

        for(iCorner = 0; iCorner < 3; iCorner++)
        {
            iVertex = a2iTriangleConnectionTable[iFlagIndex][3*iTriangle+iCorner];

            vGetColor(sColor, asEdgeVertex[iVertex], asEdgeNorm[iVertex]);
            glColor4f(sColor.fX, sColor.fY, sColor.fZ, 0.6);
            glNormal3f(asEdgeNorm[iVertex].fX,   asEdgeNorm[iVertex].fY,   asEdgeNorm[iVertex].fZ);
            glVertex3f(asEdgeVertex[iVertex].fX, asEdgeVertex[iVertex].fY, asEdgeVertex[iVertex].fZ);
        }
    }
}

//vMarchCube2 performs the Marching Tetrahedrons algorithm on a single cube by making six calls to vMarchTetrahedron
GLvoid GL_Widget::vMarchCube2(const GLfloat &fX, const GLfloat &fY, const GLfloat &fZ, const GLfloat &fScale, const GLfloat &fTv)
{
    GLint iVertex, iTetrahedron, iVertexInACube;
    GLvector asCubePosition[8];
    GLfloat  afCubeValue[8];
    GLvector asTetrahedronPosition[4];
    GLfloat  afTetrahedronValue[4];

    //Make a local copy of the cube's corner positions
    for(iVertex = 0; iVertex < 8; iVertex++)
    {
        asCubePosition[iVertex].fX = fX + a2fVertexOffset[iVertex][0]*fScale;
        asCubePosition[iVertex].fY = fY + a2fVertexOffset[iVertex][1]*fScale;
        asCubePosition[iVertex].fZ = fZ + a2fVertexOffset[iVertex][2]*fScale;
    }

    //Make a local copy of the cube's corner values
    for(iVertex = 0; iVertex < 8; iVertex++)
    {
        afCubeValue[iVertex] = (this->*fSample)(asCubePosition[iVertex].fX,asCubePosition[iVertex].fY,asCubePosition[iVertex].fZ);
    }

    for(iTetrahedron = 0; iTetrahedron < 6; iTetrahedron++)
    {
        for(iVertex = 0; iVertex < 4; iVertex++)
        {
            iVertexInACube = a2iTetrahedronsInACube[iTetrahedron][iVertex];
            asTetrahedronPosition[iVertex].fX = asCubePosition[iVertexInACube].fX;
            asTetrahedronPosition[iVertex].fY = asCubePosition[iVertexInACube].fY;
            asTetrahedronPosition[iVertex].fZ = asCubePosition[iVertexInACube].fZ;
            afTetrahedronValue[iVertex] = afCubeValue[iVertexInACube];
        }
        vMarchTetrahedron(asTetrahedronPosition, afTetrahedronValue, fTv);
    }
}


//vMarchTetrahedron performs the Marching Tetrahedrons algorithm on a single tetrahedron
GLvoid GL_Widget::vMarchTetrahedron(GLvector *pasTetrahedronPosition, GLfloat *pafTetrahedronValue, GLfloat fTv)
{
    GLint iEdge, iVert0, iVert1, iEdgeFlags, iTriangle, iCorner, iVertex, iFlagIndex = 0;
    GLfloat fOffset, fInvOffset;
    GLvector asEdgeVertex[6];
    GLvector asEdgeNorm[6];
    GLvector sColor;

    //Find which vertices are inside of the surface and which are outside
    for(iVertex = 0; iVertex < 4; iVertex++)
    {
        if(pafTetrahedronValue[iVertex] <= fTv)     iFlagIndex |= 1<<iVertex;
    }

    //Find which edges are intersected by the surface
    iEdgeFlags = aiTetrahedronEdgeFlags[iFlagIndex];

    //If the tetrahedron is entirely inside or outside of the surface, then there will be no intersections
    if(iEdgeFlags == 0)
    {
        return;
    }
    //Find the point of intersection of the surface with each edge
    // Then find the normal to the surface at those points
    for(iEdge = 0; iEdge < 6; iEdge++)
    {
        //if there is an intersection on this edge
        if(iEdgeFlags & (1<<iEdge))
        {
            iVert0 = a2iTetrahedronEdgeConnection[iEdge][0];
            iVert1 = a2iTetrahedronEdgeConnection[iEdge][1];
            fOffset = fGetOffset(pafTetrahedronValue[iVert0], pafTetrahedronValue[iVert1], fTv);
            fInvOffset = 1.0 - fOffset;

            asEdgeVertex[iEdge].fX = fInvOffset*pasTetrahedronPosition[iVert0].fX  +  fOffset*pasTetrahedronPosition[iVert1].fX;
            asEdgeVertex[iEdge].fY = fInvOffset*pasTetrahedronPosition[iVert0].fY  +  fOffset*pasTetrahedronPosition[iVert1].fY;
            asEdgeVertex[iEdge].fZ = fInvOffset*pasTetrahedronPosition[iVert0].fZ  +  fOffset*pasTetrahedronPosition[iVert1].fZ;

            vGetNormal(asEdgeNorm[iEdge], asEdgeVertex[iEdge].fX, asEdgeVertex[iEdge].fY, asEdgeVertex[iEdge].fZ);
        }
    }
    //Draw the triangles that were found.  There can be up to 2 per tetrahedron
    for(iTriangle = 0; iTriangle < 2; iTriangle++)
    {
        if(a2iTetrahedronTriangles[iFlagIndex][3*iTriangle] < 0)    break;

        for(iCorner = 0; iCorner < 3; iCorner++)
        {
            iVertex = a2iTetrahedronTriangles[iFlagIndex][3*iTriangle+iCorner];

            vGetColor(sColor, asEdgeVertex[iVertex], asEdgeNorm[iVertex]);
            glColor4f(sColor.fX, sColor.fY, sColor.fZ, 0.6);
            glNormal3f(asEdgeNorm[iVertex].fX,   asEdgeNorm[iVertex].fY,   asEdgeNorm[iVertex].fZ);
            glVertex3f(asEdgeVertex[iVertex].fX, asEdgeVertex[iVertex].fY, asEdgeVertex[iVertex].fZ);
        }
    }
}
