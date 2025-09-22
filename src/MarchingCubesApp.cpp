#ifdef __GNUG__
#pragma implementation
#pragma interface
#endif

// For compilers that support precompilation, includes "wx.h".
#include "wx/wxprec.h"

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#if !wxUSE_GLCANVAS
    #error "OpenGL required: set wxUSE_GLCANVAS to 1 and rebuild the library"
#endif

#include "MarchingCubesApp.h"
#include <iostream>
#include <cmath>

using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

//************************************************************
// MarchingCubesApp Implementation
//************************************************************
bool MarchingCubesApp::OnInit()
{
    wxSize initSize(800, 600);
    MainFrame *frame = new MainFrame(NULL, _T("MarchingCubes OpenGL Test"),  // Use _T() for ANSI compatibility
        wxDefaultPosition, initSize);
    return true;
}

IMPLEMENT_APP(MarchingCubesApp)

//************************************************************
// MainFrame Implementation
//************************************************************
BEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_MENU(wxID_EXIT, MainFrame::OnExit)
    EVT_TIMER(TIMER_ID, MainFrame::OnTimer)
    EVT_BUTTON(ID_START, MainFrame::OnStart)
    EVT_CHECKBOX(ID_WIREFRAME, MainFrame::OnWireframe)
    EVT_CHECKBOX(ID_LIGHTING, MainFrame::OnLighting)
    EVT_UPDATE_UI(ID_WIREFRAME, MainFrame::OnUpdateWireframe)
    EVT_UPDATE_UI(ID_LIGHTING, MainFrame::OnUpdateLighting)
END_EVENT_TABLE()

MainFrame::MainFrame(wxFrame *frame, const wxString& title, const wxPoint& pos,
    const wxSize& size, long style)
    : wxFrame(frame, wxID_ANY, title, pos, size, style), m_timer(this, TIMER_ID)
{
    m_topSizer = new wxBoxSizer(wxVERTICAL);

    // Create OpenGL canvas
    m_canvas = new GLCanvas(this, wxID_ANY, wxDefaultPosition, size);
    
    // Create control panel
    wxBoxSizer *controlSizer = new wxBoxSizer(wxHORIZONTAL);
    
    // Frame rate display
    wxStaticText *fpsLabel = new wxStaticText(this, -1, _T("FPS:"), 
        wxDefaultPosition, wxSize(40, 25));
    m_frameRate = new wxTextCtrl(this, ID_FRAMERATE, _T("0"), 
        wxDefaultPosition, wxSize(80, 25), wxTE_READONLY);
    
    // Controls
    m_wireframe = new wxCheckBox(this, ID_WIREFRAME, _T("Wireframe"), 
        wxDefaultPosition, wxSize(100, 25));
    m_lighting = new wxCheckBox(this, ID_LIGHTING, _T("Lighting"), 
        wxDefaultPosition, wxSize(100, 25));
    m_lighting->SetValue(true);
    
    m_start = new wxButton(this, ID_START, _T("Start"), 
        wxDefaultPosition, wxSize(100, 25));
    
    // Layout controls
    controlSizer->Add(fpsLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
    controlSizer->Add(m_frameRate, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
    controlSizer->Add(m_wireframe, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
    controlSizer->Add(m_lighting, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);
    controlSizer->AddStretchSpacer();
    controlSizer->Add(m_start, 0, wxALIGN_CENTER_VERTICAL | wxALL, 5);

    // Layout main frame
    m_topSizer->Add(m_canvas, 1, wxEXPAND, 0);
    m_topSizer->Add(controlSizer, 0, wxEXPAND | wxALL, 5);
    
    SetSizerAndFit(m_topSizer);
    Centre();
    Show(true);
    
    m_running = false;
}

void MainFrame::OnExit(wxCommandEvent& WXUNUSED(event))
{
    Close(true);
}

void MainFrame::OnStart(wxCommandEvent& event)
{
    if (m_timer.IsRunning())
    {
        m_running = false;
        m_timer.Stop();
        m_canvas->m_running = false;
        m_start->SetLabel(_T("Start"));
    }
    else
    {
        m_running = true;
        m_canvas->Reset();
        m_canvas->m_running = true;
        StartTimer();
        m_start->SetLabel(_T("Stop"));
    }
}

void MainFrame::OnWireframe(wxCommandEvent& event)
{
    m_canvas->SetWireframe(event.IsChecked());
    m_canvas->Refresh();
}

void MainFrame::OnLighting(wxCommandEvent& event)
{
    m_canvas->SetLighting(event.IsChecked());
    m_canvas->Refresh();
}

void MainFrame::OnUpdateWireframe(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->IsWireframe());
}

void MainFrame::OnUpdateLighting(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->IsLighting());
}

void MainFrame::StartTimer()
{
    m_timer.Start(m_canvas->m_timerInterval);
}

void MainFrame::OnTimer(wxTimerEvent& event)
{
    if (m_running && !m_canvas->m_running)
        m_canvas->m_running = true;
    
    m_canvas->TimeTick();
    
    wxString str = wxString::Format(_T("%.1f"), m_canvas->GetFrameRate());
    m_frameRate->SetValue(str);
    
    m_canvas->Refresh();
}

//************************************************************
// GLCanvas Implementation
//************************************************************
static int attributeList[] = {
    WX_GL_RGBA,
    WX_GL_DOUBLEBUFFER,
    WX_GL_DEPTH_SIZE, 24,
    0
};

BEGIN_EVENT_TABLE(GLCanvas, wxGLCanvas)
    EVT_SIZE(GLCanvas::OnSize)
    EVT_PAINT(GLCanvas::OnPaint)
    EVT_ERASE_BACKGROUND(GLCanvas::OnEraseBackground)
    EVT_LEFT_DOWN(GLCanvas::OnMouseDown)
    EVT_LEFT_UP(GLCanvas::OnMouseUp)
    EVT_MOTION(GLCanvas::OnMouseMove)
    EVT_MOUSEWHEEL(GLCanvas::OnMouseWheel)
END_EVENT_TABLE()

GLCanvas::GLCanvas(wxWindow *parent, wxWindowID id, const wxPoint& pos, 
    const wxSize& size, long style, const wxString& name)
    : wxGLCanvas(parent, id, pos, size, style | wxFULL_REPAINT_ON_RESIZE, name, attributeList)
{
    // Initialize view parameters
    m_viewRotX = 20.0;
    m_viewRotY = 30.0;
    m_viewRotZ = 0.0;
    m_zoom = 1.0;
    
    // Initialize mouse interaction
    m_prevMouseX = m_prevMouseY = 0;
    m_dragging = false;
    
    // Initialize rendering options
    m_wireframe = false;
    m_lighting = true;
    
    // Initialize performance tracking
    m_frameCount = 0;
    m_frameRate = 0.0;
    m_elapsedTime = 0.0;
    
    // Initialize OpenGL context - simplified for ANSI compatibility
    m_context = new wxGLContext(this);
    
    // Initialize test objects
    m_displayList = 0;
    
    // Initialize running state
    m_running = false;
    
    m_timerInterval = 16; // ~60 FPS
}

GLCanvas::~GLCanvas()
{
    if (m_context)
    {
        SetCurrent(*m_context);
        if (m_displayList > 0)
            glDeleteLists(m_displayList, 1);
        delete m_context;
    }
}

void GLCanvas::InitGL()
{
    SetCurrent(*m_context);
    
    // Set clear color
    glClearColor(0.2f, 0.2f, 0.3f, 1.0f);
    
    // Enable depth testing
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // Enable back face culling
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    
    // Setup lighting
    SetupLighting();
    
    // Create test objects
    CreateTestObjects();
    
    // Print OpenGL version
    const GLubyte *version = glGetString(GL_VERSION);
    cout << "OpenGL Version: " << version << endl;
    
    m_stopwatch.Start();
}

void GLCanvas::SetupLighting()
{
    // Light position
    GLfloat lightPos[] = {5.0f, 5.0f, 10.0f, 1.0f};
    GLfloat lightAmb[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat lightDif[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat lightSpec[] = {1.0f, 1.0f, 1.0f, 1.0f};
    
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpec);
    
    // Material properties
    GLfloat matAmb[] = {0.3f, 0.3f, 0.3f, 1.0f};
    GLfloat matDif[] = {0.7f, 0.7f, 0.7f, 1.0f};
    GLfloat matSpec[] = {0.5f, 0.5f, 0.5f, 1.0f};
    GLfloat matShin = 50.0f;
    
    glMaterialfv(GL_FRONT, GL_AMBIENT, matAmb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDif);
    glMaterialfv(GL_FRONT, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT, GL_SHININESS, matShin);
    
    glEnable(GL_LIGHT0);
    if (m_lighting)
        glEnable(GL_LIGHTING);
    else
        glDisable(GL_LIGHTING);
    
    glEnable(GL_NORMALIZE);
}

void GLCanvas::SetupViewport(int width, int height)
{
    glViewport(0, 0, width, height);
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    GLfloat aspect = (GLfloat)height / (GLfloat)width;
    glFrustum(-1.0 * m_zoom, 1.0 * m_zoom, -aspect * m_zoom, aspect * m_zoom, 5.0, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -15.0f);
}

void GLCanvas::CreateTestObjects()
{
    m_testMesh.clear();
    
    // Create a simple cube by default
    CreateCube();
    
    // Create display list for better performance
    if (m_displayList > 0)
        glDeleteLists(m_displayList, 1);
    
    m_displayList = glGenLists(1);
    glNewList(m_displayList, GL_COMPILE);
    
    glBegin(GL_TRIANGLES);
    for (size_t i = 0; i < m_testMesh.size(); i++)
    {
        const Triangle& tri = m_testMesh[i];
        for (int j = 0; j < 3; j++)
        {
            glNormal3f(tri.v[j].nx, tri.v[j].ny, tri.v[j].nz);
            glVertex3f(tri.v[j].x, tri.v[j].y, tri.v[j].z);
        }
    }
    glEnd();
    
    glEndList();
}

void GLCanvas::CreateCube()
{
    m_testMesh.clear();
    
    // Define cube vertices (using right-handed coordinate system)
    float size = 2.0f;
    Vertex vertices[8] = {
        // Bottom face (z = -size)
        Vertex(-size, -size, -size),  // 0: bottom-left-back
        Vertex( size, -size, -size),  // 1: bottom-right-back  
        Vertex( size,  size, -size),  // 2: top-right-back
        Vertex(-size,  size, -size),  // 3: top-left-back
        // Top face (z = +size)
        Vertex(-size, -size,  size),  // 4: bottom-left-front
        Vertex( size, -size,  size),  // 5: bottom-right-front
        Vertex( size,  size,  size),  // 6: top-right-front
        Vertex(-size,  size,  size)   // 7: top-left-front
    };
    
    // Define cube faces with correct counter-clockwise winding
    // Each face is defined as two triangles with proper winding order
    struct Face {
        int v1, v2, v3;  // Triangle vertices (counter-clockwise)
        float nx, ny, nz; // Face normal
    };
    
    Face faces[12] = {
        // Front face (z = +size) - looking at positive Z
        {4, 5, 6,  0, 0, 1}, {4, 6, 7,  0, 0, 1},
        
        // Back face (z = -size) - looking at negative Z  
        {1, 0, 3,  0, 0, -1}, {1, 3, 2,  0, 0, -1},
        
        // Left face (x = -size) - looking at negative X
        {0, 4, 7,  -1, 0, 0}, {0, 7, 3,  -1, 0, 0},
        
        // Right face (x = +size) - looking at positive X
        {5, 1, 2,  1, 0, 0}, {5, 2, 6,  1, 0, 0},
        
        // Top face (y = +size) - looking at positive Y
        {3, 7, 6,  0, 1, 0}, {3, 6, 2,  0, 1, 0},
        
        // Bottom face (y = -size) - looking at negative Y
        {0, 1, 5,  0, -1, 0}, {0, 5, 4,  0, -1, 0}
    };
    
    // Create triangles
    for (int i = 0; i < 12; i++)
    {
        Triangle tri;
        
        // Set vertices with correct winding order
        tri.v[0] = vertices[faces[i].v1];
        tri.v[1] = vertices[faces[i].v2]; 
        tri.v[2] = vertices[faces[i].v3];
        
        // Set normals
        tri.v[0].nx = faces[i].nx; tri.v[0].ny = faces[i].ny; tri.v[0].nz = faces[i].nz;
        tri.v[1].nx = faces[i].nx; tri.v[1].ny = faces[i].ny; tri.v[1].nz = faces[i].nz;
        tri.v[2].nx = faces[i].nx; tri.v[2].ny = faces[i].ny; tri.v[2].nz = faces[i].nz;
        
        m_testMesh.push_back(tri);
    }
    
    cout << "Created cube with " << m_testMesh.size() << " triangles" << endl;
}

void GLCanvas::RenderMesh()
{
    if (m_displayList > 0)
    {
        glCallList(m_displayList);
    }
}

void GLCanvas::CalculateFrameRate()
{
    m_frameCount++;
    m_elapsedTime = m_stopwatch.Time() * 1e-3;
    
    if (m_elapsedTime > 0)
        m_frameRate = m_frameCount / m_elapsedTime;
}

void GLCanvas::TimeTick()
{
    CalculateFrameRate();
    
    // Rotate the object
    if (m_running)
    {
        m_viewRotY += 1.0;
        if (m_viewRotY >= 360.0)
            m_viewRotY -= 360.0;
    }
}

void GLCanvas::Reset()
{
    m_elapsedTime = 0;
    m_frameCount = 0;
    m_frameRate = 0.0;
    m_stopwatch.Start();
}

void GLCanvas::SetWireframe(bool wireframe)
{
    m_wireframe = wireframe;
    SetCurrent(*m_context);
    if (m_wireframe)
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    else
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
}

void GLCanvas::SetLighting(bool lighting)
{
    m_lighting = lighting;
    SetCurrent(*m_context);
    if (m_lighting)
        glEnable(GL_LIGHTING);
    else
        glDisable(GL_LIGHTING);
}

void GLCanvas::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    wxPaintDC dc(this);
    
    if (!GetContext()) return;
    
    SetCurrent(*m_context);
    
    static bool initialized = false;
    if (!initialized)
    {
        InitGL();
        initialized = true;
    }
    
    // Clear buffers
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Setup modelview matrix
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -15.0f);
    
    // Apply rotations
    glRotatef((float)m_viewRotX, 1.0f, 0.0f, 0.0f);
    glRotatef((float)m_viewRotY, 0.0f, 1.0f, 0.0f);
    glRotatef((float)m_viewRotZ, 0.0f, 0.0f, 1.0f);
    
    // Set color
    if (!m_lighting)
        glColor3f(0.7f, 0.7f, 0.7f);
    
    // Render the mesh
    RenderMesh();
    
    // Swap buffers
    SwapBuffers();
}

void GLCanvas::OnSize(wxSizeEvent& event)
{
    wxGLCanvas::OnSize(event);
    
    int width, height;
    GetClientSize(&width, &height);
    
    if (GetContext())
    {
        SetCurrent(*m_context);
        SetupViewport(width, height);
    }
}

void GLCanvas::OnEraseBackground(wxEraseEvent& WXUNUSED(event))
{
    // Do nothing to avoid flashing
}

void GLCanvas::OnMouseDown(wxMouseEvent& event)
{
    m_prevMouseX = event.GetX();
    m_prevMouseY = event.GetY();
    m_dragging = true;
    CaptureMouse();
}

void GLCanvas::OnMouseUp(wxMouseEvent& event)
{
    if (m_dragging)
    {
        m_dragging = false;
        ReleaseMouse();
    }
}

void GLCanvas::OnMouseMove(wxMouseEvent& event)
{
    if (m_dragging)
    {
        int x = event.GetX();
        int y = event.GetY();
        
        double dx = x - m_prevMouseX;
        double dy = y - m_prevMouseY;
        
        int width, height;
        GetClientSize(&width, &height);
        
        double thetaY = 360.0 * dx / (double)width;
        double thetaX = -360.0 * dy / (double)height;
        
        m_viewRotX += thetaX;
        m_viewRotY += thetaY;
        
        m_prevMouseX = x;
        m_prevMouseY = y;
        
        Refresh();
    }
}

void GLCanvas::OnMouseWheel(wxMouseEvent& event)
{
    int rotation = event.GetWheelRotation();
    double delta = rotation > 0 ? 0.9 : 1.1;
    
    m_zoom *= delta;
    if (m_zoom < 0.1) m_zoom = 0.1;
    if (m_zoom > 10.0) m_zoom = 10.0;
    
    int width, height;
    GetClientSize(&width, &height);
    if (GetContext())
    {
        SetCurrent(*m_context);
        SetupViewport(width, height);
    }
    
    Refresh();
}
