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
    wxSize initSize(1000, 700);
    MainFrame *frame = new MainFrame(NULL, _T("MarchingCubes OpenGL Visualization"),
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
    EVT_BUTTON(ID_GENERATE_MESH, MainFrame::OnGenerateMesh)
    EVT_BUTTON(ID_SAVE_OBJ, MainFrame::OnSaveOBJ)
    EVT_CHECKBOX(ID_WIREFRAME, MainFrame::OnWireframe)
    EVT_CHECKBOX(ID_LIGHTING, MainFrame::OnLighting)
    EVT_CHECKBOX(ID_SMOOTH_NORMALS, MainFrame::OnSmoothNormals)
    EVT_CHOICE(ID_FIELD_TYPE, MainFrame::OnFieldType)
	EVT_CHOICE(ID_SCENE_TYPE, MainFrame::OnSceneType)
    EVT_SLIDER(ID_ISO_VALUE, MainFrame::OnIsoValue)
    EVT_SPINCTRL(ID_RESOLUTION, MainFrame::OnResolution)
    EVT_UPDATE_UI(ID_WIREFRAME, MainFrame::OnUpdateWireframe)
    EVT_UPDATE_UI(ID_LIGHTING, MainFrame::OnUpdateLighting)
    EVT_UPDATE_UI(ID_SMOOTH_NORMALS, MainFrame::OnUpdateSmoothNormals)
END_EVENT_TABLE()

MainFrame::MainFrame(wxFrame *frame, const wxString& title, const wxPoint& pos,
    const wxSize& size, long style)
    : wxFrame(frame, wxID_ANY, title, pos, size, style), m_timer(this, TIMER_ID)
{
    m_topSizer = new wxBoxSizer(wxVERTICAL);

    // Create OpenGL canvas
    m_canvas = new GLCanvas(this, wxID_ANY, wxDefaultPosition, wxSize(800, 500));
    
    // Create control panel
    wxBoxSizer *mainControlSizer = new wxBoxSizer(wxVERTICAL);
    
    // Top row - basic controls
    wxBoxSizer *topRowSizer = new wxBoxSizer(wxHORIZONTAL);
    
    // Frame rate display
    wxStaticText *fpsLabel = new wxStaticText(this, -1, _T("FPS:"), 
        wxDefaultPosition, wxSize(40, 25));
    m_frameRate = new wxTextCtrl(this, ID_FRAMERATE, _T("0"), 
        wxDefaultPosition, wxSize(60, 25), wxTE_READONLY);
    
    // Basic rendering controls
    m_wireframe = new wxCheckBox(this, ID_WIREFRAME, _T("Wireframe"), 
        wxDefaultPosition, wxSize(80, 25));
    m_lighting = new wxCheckBox(this, ID_LIGHTING, _T("Lighting"), 
        wxDefaultPosition, wxSize(80, 25));
    m_lighting->SetValue(true);
    
    m_smoothNormals = new wxCheckBox(this, ID_SMOOTH_NORMALS, _T("Smooth"), 
        wxDefaultPosition, wxSize(70, 25));
    
    // Third row - Performance monitoring
    wxBoxSizer *perfRowSizer = new wxBoxSizer(wxHORIZONTAL);

    wxStaticText *timeLabel = new wxStaticText(this, -1, _T("Build Time:"));
    m_buildTime = new wxTextCtrl(this, -1, _T("0.0s"), 
        wxDefaultPosition, wxSize(80, 25), wxTE_READONLY);

    wxStaticText *memLabel = new wxStaticText(this, -1, _T("Memory:"));
    m_memoryUsage = new wxTextCtrl(this, -1, _T("0 MB"), 
        wxDefaultPosition, wxSize(80, 25), wxTE_READONLY);

    wxStaticText *triLabel = new wxStaticText(this, -1, _T("Triangles:"));
    m_triangleCount = new wxTextCtrl(this, -1, _T("0"), 
        wxDefaultPosition, wxSize(80, 25), wxTE_READONLY);

    // Layout performance row
    perfRowSizer->Add(timeLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    perfRowSizer->Add(m_buildTime, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    perfRowSizer->Add(memLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    perfRowSizer->Add(m_memoryUsage, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    perfRowSizer->Add(triLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    perfRowSizer->Add(m_triangleCount, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);

    // Add to main layout
   // mainControlSizer->Add(perfRowSizer, 0, wxEXPAND | wxALL, 5);
    
    m_start = new wxButton(this, ID_START, _T("Start"), 
        wxDefaultPosition, wxSize(60, 25));
    
    // Layout top row
    topRowSizer->Add(fpsLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->Add(m_frameRate, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->Add(m_wireframe, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->Add(m_lighting, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->Add(m_smoothNormals, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->Add(perfRowSizer, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    topRowSizer->AddStretchSpacer();
    topRowSizer->Add(m_start, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);

    // Second row - MarchingCubes controls
    wxBoxSizer *mcRowSizer = new wxBoxSizer(wxHORIZONTAL);
    
    // Scene type selection - ADD THIS FIRST
    wxStaticText *sceneLabel = new wxStaticText(this, -1, _T("Scene:"));
    m_sceneType = new wxChoice(this, ID_SCENE_TYPE);  // Make this a member variable
    m_sceneType->Append(_T("Single"));
    m_sceneType->Append(_T("Multiple"));
    m_sceneType->Append(_T("Grid"));
    m_sceneType->SetSelection(0); // Default to multiple objects

    
    // Field type selection
    wxStaticText *fieldLabel = new wxStaticText(this, -1, _T("Field:"));
    m_fieldType = new wxChoice(this, ID_FIELD_TYPE);
    m_fieldType->Append(_T("Sphere"));
    m_fieldType->Append(_T("Cube"));
    m_fieldType->Append(_T("Noisy Sphere"));
    m_fieldType->Append(_T("Terrain"));
    m_fieldType->SetSelection(2);
    
    // ISO value slider
    wxStaticText *isoLabel = new wxStaticText(this, -1, _T("ISO:"));
    m_isoValue = new wxSlider(this, ID_ISO_VALUE, 0, -100, 100, 
        wxDefaultPosition, wxSize(100, 25));
    
    // Resolution control
    wxStaticText *resLabel = new wxStaticText(this, -1, _T("Detail:"));
    m_resolution = new wxSpinCtrl(this, ID_RESOLUTION, _T("8"), 
        wxDefaultPosition, wxSize(60, 25), wxSP_ARROW_KEYS, 4, 32, 8);
    
    // Generate and save buttons
    m_generateMesh = new wxButton(this, ID_GENERATE_MESH, _T("Generate"), 
        wxDefaultPosition, wxSize(80, 25));
    m_saveOBJ = new wxButton(this, ID_SAVE_OBJ, _T("Save OBJ"), 
        wxDefaultPosition, wxSize(80, 25));
    
    // Layout second row
    mcRowSizer->Add(sceneLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_sceneType, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(fieldLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_fieldType, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(isoLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_isoValue, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(resLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_resolution, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->AddStretchSpacer();
    mcRowSizer->Add(m_generateMesh, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_saveOBJ, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);

    // Combine control rows
    mainControlSizer->Add(topRowSizer, 0, wxEXPAND | wxALL, 5);
    mainControlSizer->Add(mcRowSizer, 0, wxEXPAND | wxALL, 5);

    // Layout main frame
    m_topSizer->Add(m_canvas, 1, wxEXPAND, 0);
    m_topSizer->Add(mainControlSizer, 0, wxEXPAND | wxALL, 0);
    
    SetSizerAndFit(m_topSizer);
    Centre();
    Show(true);
    
    m_running = false;
    
    // Initialize with MarchingCubes mesh
    m_canvas->UseMarchingCubes(true);
    //m_canvas->GenerateMarchingCubesMesh();
    m_canvas->SetSceneType(MarchingCubes::SINGLE_OBJECT);
    m_canvas->RebuildScene();
}

void MainFrame::UpdatePerformanceStats(double timeSeconds, size_t memoryMB, size_t triangles) {
    m_buildTime->SetValue(wxString::Format(_T("%.1f s"), timeSeconds));
    m_memoryUsage->SetValue(wxString::Format(_T("%.1f MB"), memoryMB/1.0e6));
    m_triangleCount->SetValue(wxString::Format(_T("%.1f k"), triangles/1.0e3));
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

void MainFrame::OnGenerateMesh(wxCommandEvent& event)
{
    m_canvas->GenerateMarchingCubesMesh();
}

void MainFrame::OnSaveOBJ(wxCommandEvent& event)
{
    wxFileDialog saveDialog(this, _T("Save OBJ file"), _T(""), _T("marchingcubes.obj"),
        _T("OBJ files (*.obj)|*.obj"), wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    
    if (saveDialog.ShowModal() == wxID_OK)
    {
        m_canvas->SaveMeshToOBJ(saveDialog.GetPath());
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

void MainFrame::OnSmoothNormals(wxCommandEvent& event)
{
    m_canvas->SetSmoothNormals(event.IsChecked());
    m_canvas->RebuildScene();
    m_canvas->Refresh();
}

void MainFrame::OnFieldType(wxCommandEvent& event)
{
   MarchingCubes::FieldType type;
	switch (event.GetSelection())
	{
		case 0: type = MarchingCubes::SPHERE; break;
		case 1: type = MarchingCubes::CUBE; break;
		case 2: type = MarchingCubes::NOISE; break;
		case 3: type = MarchingCubes::TERRAIN; break;
		default: type = MarchingCubes::NOISE; break;
	}

    m_canvas->SetFieldType(type);
    m_canvas->RebuildScene();
    m_canvas->Refresh();
}
void MainFrame::OnSceneType(wxCommandEvent& event)
{
	MarchingCubes::SceneType type;
    switch (event.GetSelection())
    {
        default:
        case 0: type = MarchingCubes::SINGLE_OBJECT; break;
        case 1: type = MarchingCubes::MULTIPLE_OBJECTS; break;
        case 2: type = MarchingCubes::CUSTOM_SCENE; break;
    }
    m_canvas->SetSceneType(type);
    m_canvas->MakeDisplayList();
    m_canvas->Refresh();
}
void MainFrame::OnIsoValue(wxCommandEvent& event)
{
    float isoValue = (float)m_isoValue->GetValue() / 100.0f; // Convert to -1.0 to 1.0 range
    m_canvas->SetIsoValue(isoValue);
}

void MainFrame::OnResolution(wxSpinEvent& event)
{
    m_canvas->SetResolution(event.GetValue());
}

void MainFrame::OnUpdateWireframe(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->IsWireframe());
}

void MainFrame::OnUpdateLighting(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->IsLighting());
}

void MainFrame::OnUpdateSmoothNormals(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->IsSmoothNormals());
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
    m_viewRotX = 40.0;  // Look down at ~60 degree angle
	m_viewRotY = 0.0;   // Changed from 30.0  
	m_viewRotZ = 0.0;
	m_zoom = 1.0;
	    
    // Initialize mouse interaction
    m_prevMouseX = m_prevMouseY = 0;
    m_dragging = false;
    
    // Initialize rendering options
    m_wireframe = false;
    m_lighting = true;
    m_smoothNormals = false;
    
    // Initialize performance tracking
    m_frameCount = 0;
    m_frameRate = 0.0;
    m_elapsedTime = 0.0;
    
    // Initialize OpenGL context
    m_context = new wxGLContext(this);
    
    // Initialize mesh objects
    m_displayList = 0;
    m_useMarchingCubes = true;
    m_baseResolution = 8.0f;  // Default value
    
    // Initialize MarchingCubes parameters
    m_fieldType = MarchingCubes::NOISE;
    m_isoValue = 0.0f;
    m_resolution = 8; // integer choice value
    m_objectCenter = Vector3(0, 0, 0);
    m_objectSize = Vector3(4, 4, 4);
    
    // Initialize MarchingCubes scene
    m_scene = std::unique_ptr<MarchingCubesScene>(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0.0f, 0.0f, 8.0f));
    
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
    glClearColor(0.4f, 0.5f, 0.7f, 1.0f);
    
    // Enable depth testing
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    
    // Enable back face culling
    //glDisable(GL_CULL_FACE);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    
    // Setup lighting
    SetupLighting();
    
    // Create initial objects
    CreateCube();
    MakeDisplayList();
    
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
    glFrustum(-1.0 * m_zoom, 1.0 * m_zoom, -aspect * m_zoom, aspect * m_zoom, 1.0, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -15.0f);
}

void GLCanvas::MakeDisplayList() {
	// Rebuild display list
	if (m_displayList > 0)
		glDeleteLists(m_displayList, 1);

	m_displayList = glGenLists(1);
	glNewList(m_displayList, GL_COMPILE);

	glBegin(GL_TRIANGLES);

	if (m_useMarchingCubes) {
		for (size_t i = 0; i < m_marchingCubesMesh.size(); i++) {
			const GLTriangle &tri = m_marchingCubesMesh[i];
			for (int j = 0; j < 3; j++) {
				glNormal3f(tri.v[j].nx, tri.v[j].ny, tri.v[j].nz);
				glVertex3f(tri.v[j].x, tri.v[j].y, tri.v[j].z);
			}
		}
	} else {
		for (size_t i = 0; i < m_testMesh.size(); i++) {
			const GLTriangle &tri = m_testMesh[i];
			for (int j = 0; j < 3; j++) {
				glNormal3f(tri.v[j].nx, tri.v[j].ny, tri.v[j].nz);
				glVertex3f(tri.v[j].x, tri.v[j].y, tri.v[j].z);
			}
		}
	}

	glEnd();
	glEndList();
//    
//    cout << "Created display list with " 
//         << (m_useMarchingCubes ? m_marchingCubesMesh.size() : m_testMesh.size()) 
//         << " triangles" << endl;
}

void GLCanvas::CreateCube()
{
    m_testMesh.clear();
    
    float size = 2.0f;
    GLVertex vertices[8] = {
        GLVertex(-size, -size, -size, 0, 0, 0),  // 0
        GLVertex( size, -size, -size, 0, 0, 0),  // 1
        GLVertex( size,  size, -size, 0, 0, 0),  // 2
        GLVertex(-size,  size, -size, 0, 0, 0),  // 3
        GLVertex(-size, -size,  size, 0, 0, 0),  // 4
        GLVertex( size, -size,  size, 0, 0, 0),  // 5
        GLVertex( size,  size,  size, 0, 0, 0),  // 6
        GLVertex(-size,  size,  size, 0, 0, 0)   // 7
    };
    
    struct Face {
        int v1, v2, v3;
        float nx, ny, nz;
    };
    
    Face faces[12] = {
        // Front face
        {4, 5, 6,  0, 0, 1}, {4, 6, 7,  0, 0, 1},
        // Back face
        {1, 0, 3,  0, 0, -1}, {1, 3, 2,  0, 0, -1},
        // Left face
        {0, 4, 7,  -1, 0, 0}, {0, 7, 3,  -1, 0, 0},
        // Right face
        {5, 1, 2,  1, 0, 0}, {5, 2, 6,  1, 0, 0},
        // Top face
        {3, 7, 6,  0, 1, 0}, {3, 6, 2,  0, 1, 0},
        // Bottom face
        {0, 1, 5,  0, -1, 0}, {0, 5, 4,  0, -1, 0}
    };
    
    for (int i = 0; i < 12; i++)
    {
        GLTriangle tri;
        tri.v[0] = vertices[faces[i].v1];
        tri.v[1] = vertices[faces[i].v2];
        tri.v[2] = vertices[faces[i].v3];
        
        // Set normals
        for (int j = 0; j < 3; j++)
        {
            tri.v[j].nx = faces[i].nx;
            tri.v[j].ny = faces[i].ny;
            tri.v[j].nz = faces[i].nz;
        }
        
        m_testMesh.push_back(tri);
    }
}

void GLCanvas::ConvertMarchingCubesTriangles(const std::vector<Triangle>& mcTriangles)
{
    m_marchingCubesMesh.clear();
    m_marchingCubesMesh.reserve(mcTriangles.size());
    
    for (const Triangle& mcTri : mcTriangles)
    {
        GLTriangle glTri;
        for (int i = 0; i < 3; i++)
        {
            glTri.v[i] = GLVertex(mcTri.vertices[i], mcTri.normal);
        }
        m_marchingCubesMesh.push_back(glTri);
    }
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
        m_viewRotY += 0.5;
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

void GLCanvas::SetSmoothNormals(bool smooth)
{
    m_smoothNormals = smooth;
}

void GLCanvas::SetFieldType(MarchingCubes::FieldType type)
{
    m_fieldType = type;
	MarchingCubes::field_type=m_fieldType;
}

void GLCanvas::SetIsoValue(float value)
{
    m_isoValue = value;
    RebuildScene();
}

void GLCanvas::SetResolution(int resolution)
{
	m_baseResolution = (float)resolution;
    MarchingCubes::baseResolution = m_baseResolution;

    RebuildScene();
    // Note: Resolution changes require mesh regeneration
}


void GLCanvas::GenerateMarchingCubesMesh()
{
    //CreateMarchingCubesMesh();
    MakeDisplayList(); // Rebuild display list
    Refresh();
}

void GLCanvas::SaveMeshToOBJ(const wxString& filename)
{
    if (!m_useMarchingCubes || m_marchingCubesMesh.empty())
    {
        wxMessageBox(_T("No MarchingCubes mesh to save!"), _T("Error"));
        return;
    }
    
    // Convert wxString to std::string
    std::string stdFilename(filename.mb_str());
    
    // Use the MarchingCubes scene to save
    if (m_scene)
    {
        m_scene->saveScene(stdFilename, false); // Don't include markers in OpenGL version
        wxMessageBox(wxString::Format(_T("Saved %zu triangles to %s"), 
            m_marchingCubesMesh.size(), filename), _T("Save Complete"));
    }
}

void GLCanvas::UseMarchingCubes(bool use)
{
    m_useMarchingCubes = use;
    MakeDisplayList();
}

void GLCanvas::SetSceneType(MarchingCubes::SceneType type)
{
	m_type=type;
	MarchingCubes::scene_type=m_type;
	RebuildScene();
}

void GLCanvas::RebuildScene()
{
    auto startTime = std::chrono::high_resolution_clock::now();

    switch(m_type) {
        case MarchingCubes::SINGLE_OBJECT:
        	std::cout<<"Single Object"<<std::endl;
            CreateSingleObjectScene();
            break;
        case MarchingCubes::MULTIPLE_OBJECTS:
        	std::cout<<"Multiple Objects"<<std::endl;
            CreateMultiObjectScene();
            break;
        case MarchingCubes::CUSTOM_SCENE:
        	if(MarchingCubes::field_type==MarchingCubes::TERRAIN)
            	CreateTerrainScene();
        	else
        		CreateGridScene();
            break;
    }
    GenerateMarchingCubesMesh();  // Add this line
    auto endTime = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
     
     // Update performance display
    updatePerformanceDisplay(duration.count(), m_marchingCubesMesh.size());
 
}
void GLCanvas::CreateSingleObjectScene()
{
    //cout << "Creating single object scene..." << endl;
    
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 12));
    
    m_scene->addObject(Vector3(0, 0, -2), Vector3(4, 4, 4), "main_object");
    
    auto mcTriangles = m_scene->generateScene(true);
    ConvertMarchingCubesTriangles(mcTriangles);
    
    //cout << "Single object: " << m_marchingCubesMesh.size() << " triangles" << endl;
}
void GLCanvas::CreateMultiObjectScene()
{
    //cout << "Creating multi-object scene..." << endl;
    
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 8));
    
    // Multiple objects at different distances (like your original code)
    m_scene->addObject(Vector3(0, 0, -2), Vector3(2, 2, 2), "close");
    m_scene->addObject(Vector3(4, 0, -6), Vector3(2, 2, 2), "medium_right");  
    m_scene->addObject(Vector3(-4, 0, -6), Vector3(2, 2, 2), "medium_left");
    m_scene->addObject(Vector3(0, 4, -10), Vector3(3, 3, 3), "far_up");
    m_scene->addObject(Vector3(0, -4, -10), Vector3(3, 3, 3), "far_down");
    m_scene->addObject(Vector3(6, 2, -14), Vector3(3, 3, 3), "very_far_right");
    m_scene->addObject(Vector3(-6, -2, -18), Vector3(4, 4, 4), "distant");
    
    auto mcTriangles = m_scene->generateScene(true);
    ConvertMarchingCubesTriangles(mcTriangles);
    
    //cout << "Multi-object scene: " << m_marchingCubesMesh.size() << " triangles" << endl;
}

void GLCanvas::CreateGridScene()
{
    //cout << "Creating custom scene..." << endl;
    
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    MarchingCubes::baseResolution = m_baseResolution;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 8));
    
    // Create a grid of objects
    for (int x = -2; x <= 2; x += 2) {
        for (int y = -2; y <= 2; y += 2) {
            for (int z = -6; z >= -12; z -= 3) {
                Vector3 pos(x * 2.0f, y * 2.0f, z);
                Vector3 size(1.5f, 1.5f, 1.5f);
                wxString name = wxString::Format("obj_%d_%d_%d", x, y, z);
                m_scene->addObject(pos, size, std::string(name.mb_str()));
            }
        }
    }
    
    auto mcTriangles = m_scene->generateScene(true);
    ConvertMarchingCubesTriangles(mcTriangles);
    
    //cout << "Custom grid scene: " << m_marchingCubesMesh.size() << " triangles" << endl;
}
void GLCanvas::CreateTerrainScene()
{
    cout << "Creating terrain grid scene..." << endl;
    
    // Force terrain field for grid scene only
    MarchingCubes::setField(MarchingCubes::TERRAIN);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    
    m_scene.reset(new MarchingCubesScene());
    //m_scene->setViewpoint(Vector3(0, 2, 0)); // Eye level for terrain
    m_scene->setViewpoint(Vector3(0, 10, 8)); // Higher Y position for aerial view
    
    generateTerrainGrid();
    
    auto mcTriangles = m_scene->generateScene(true);
    ConvertMarchingCubesTriangles(mcTriangles);
    
    cout << "Terrain grid: " << m_marchingCubesMesh.size() << " triangles" << endl;
}
float GLCanvas::calculateTerrainCubeSize(float distance, float targetScreenSize) {
    // Perspective projection: screen size = world size / distance
    // So: world size = screen size * distance
    float worldSize = targetScreenSize * distance * 0.1f; // Scale factor
    
    // Clamp to reasonable bounds
    return std::max(0.5f, std::min(8.0f, worldSize));
}

Vector3 GLCanvas::getOpenGLCameraPosition() {
    // Calculate camera position from your OpenGL transformation matrices
    // This is a simplified version - you'd need to extract from your actual view matrix
    float distance = 15.0f; // Your camera distance
    float radX = m_viewRotX * M_PI / 180.0f;
    float radY = m_viewRotY * M_PI / 180.0f;
    
    return Vector3(
        distance * sin(radY) * cos(radX),
        distance * sin(radX),
        distance * cos(radY) * cos(radX)
    );
}
#ifdef UNIFORM_GRID
void GLCanvas::generateTerrainGrid() {
    Vector3 viewpoint = getOpenGLCameraPosition();
    
    // Reduced terrain parameters for performance
    float patchSize = 6.0f;     // Larger patches
    float overlapRatio = 0.1f;  // Less overlap
    int gridRadius = 4;         // Smaller grid: 9x9 instead of 17x17
    
    float spacing = patchSize * (1.0f - overlapRatio);
    
    for (int x = -gridRadius; x <= gridRadius; x++) {
        for (int z = -gridRadius; z <= gridRadius; z++) {
            Vector3 patchCenter(
                viewpoint.x + x * spacing,
                0.0f,
                viewpoint.z + z * spacing
            );
            
            // Simpler distance calculation
            float distance = std::max(abs(x), abs(z)) + 1.0f;
            float scaledPatchSize = patchSize * (1.0f + distance * 0.2f);
            
            Vector3 size(scaledPatchSize, scaledPatchSize * 0.6f, scaledPatchSize);
            
            wxString name = wxString::Format("patch_%d_%d", x, z);
            m_scene->addObject(patchCenter, size, std::string(name.mb_str()));
        }
    }
    
    std::cout << "Generated " << ((2*gridRadius+1) * (2*gridRadius+1)) << " terrain patches" << std::endl;
}
#else
void GLCanvas::generateTerrainGrid() {
    Vector3 terrainCenter(0, 0, 0);
    Vector3 cameraPos = getOpenGLCameraPosition();
    float cameraDistance = cameraPos.length();
    
    float patchSize = 3.0f;
    float maxViewDistance = 20.0f;
    
    // Calculate grid size needed to reach the view distance
    int gridRadius = (int)ceil(maxViewDistance / patchSize) + 2; // +2 for buffer
    
    std::cout << "Camera distance: " << cameraDistance << " Grid radius: " << gridRadius << std::endl;
    
    int patchesGenerated = 0;
    int patchesCulled = 0;
    
    for (int x = -gridRadius; x <= gridRadius; x++) {
        for (int z = -gridRadius; z <= gridRadius; z++) {
            Vector3 patchCenter(terrainCenter.x + x * patchSize, 0.0f, terrainCenter.z + z * patchSize);
            
            if (isPatchVisible(patchCenter, cameraPos)) {
                Vector3 size(patchSize, patchSize * 0.5f, patchSize);
                wxString name = wxString::Format("patch_%d_%d", x, z);
                m_scene->addObject(patchCenter, size, std::string(name.mb_str()));
                patchesGenerated++;
            } else {
                patchesCulled++;
            }
        }
    }
    
    std::cout << "Generated " << patchesGenerated << " patches, culled " << patchesCulled << std::endl;
}
#endif
bool GLCanvas::isPatchVisible(const Vector3& patchCenter, const Vector3& viewpoint) {
    Vector3 toCenter = patchCenter - viewpoint;
    
    // Square distance culling for consistent horizon
    if (!(abs(toCenter.x) < 20.0f && abs(toCenter.z) < 20.0f)) {
        return false;
    }
    
    // Add view direction culling for patches behind camera
    Vector3 cameraToOrigin = Vector3(0, 0, 0) - viewpoint;
    Vector3 cameraToOriginNorm = cameraToOrigin.normalize();
    Vector3 toCenterNorm = toCenter.normalize();
    
    // Dot product: positive = in front, negative = behind
    float dot = cameraToOriginNorm.x * toCenterNorm.x + 
                cameraToOriginNorm.z * toCenterNorm.z;
    
    // Allow wide field of view (about 160 degrees total)
    return dot > -0.8f;
}
void GLCanvas::updatePerformanceDisplay(long buildTimeMs, size_t triangleCount) {
    double buildTimeSeconds = buildTimeMs / 1000.0;
    size_t memoryMB = 0;
    
    if (m_scene) {
        auto sceneStats = m_scene->getPerformanceStats();
        buildTimeSeconds = sceneStats.totalBuildTime; // Use actual build time from objects
        memoryMB = sceneStats.totalMemoryMB;
        triangleCount = sceneStats.totalTriangles; // Use actual triangle count
    }
    
    MainFrame* parent = dynamic_cast<MainFrame*>(GetParent());
    if (parent) {
        parent->UpdatePerformanceStats(buildTimeSeconds, memoryMB, triangleCount);
    }
}

ViewFrustum GLCanvas::getCurrentViewFrustum() {
    ViewFrustum frustum;
    
    // Calculate camera position from your rotation parameters
    float distance = 15.0f / m_zoom;
    float radX = -m_viewRotX * M_PI / 180.0f;
    float radY = m_viewRotY * M_PI / 180.0f;
    
    frustum.position = Vector3(
        distance * sin(radY) * cos(radX),
        distance * sin(radX), 
        distance * cos(radY) * cos(radX)
    );
    
    // Calculate view direction vectors
    frustum.forward = Vector3(0, 0, 0) - frustum.position;
    frustum.forward = frustum.forward.normalize();
    
    frustum.up = Vector3(0, 1, 0);
    frustum.right = Vector3(
        frustum.forward.y * frustum.up.z - frustum.forward.z * frustum.up.y,
        frustum.forward.z * frustum.up.x - frustum.forward.x * frustum.up.z,
        frustum.forward.x * frustum.up.y - frustum.forward.y * frustum.up.x
    ).normalize();
    
    // Set frustum parameters
    frustum.fov = 45.0f * M_PI / 180.0f; // Match your glFrustum call
    frustum.aspect = 1.33f; // You'll need to get actual aspect ratio
    frustum.nearDist = 5.0f;
    frustum.farDist = 100.0f;
    
    return frustum;
}

bool GLCanvas::isPatchInFrustum(const Vector3& patchCenter, float patchSize, const ViewFrustum& frustum) {
    // Simple distance + angle check
    Vector3 toCenter = patchCenter - frustum.position;
    float distance = toCenter.length();
    
    // Cull by distance
    if (distance > 25.0f) return false; // Adjust max distance
    
    // Cull by angle from view direction  
    Vector3 toCenterNorm = toCenter.normalize();
    float dot = toCenterNorm.x * frustum.forward.x + toCenterNorm.y * frustum.forward.y + toCenterNorm.z * frustum.forward.z;
    float angle = acos(dot);
    
    return angle < 70.0f * M_PI / 180.0f; // ~70 degree field of view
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
    
    // Set color for non-lit rendering
    if (!m_lighting)
        glColor3f(0.7f, 0.7f, 0.9f);
    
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
