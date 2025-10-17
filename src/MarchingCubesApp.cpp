#ifdef __GNUG__
#pragma implementation
#pragma interface
#endif

#include "wx/wxprec.h"

#ifndef WX_PRECOMP
#include "wx/wx.h"
#endif

#if !wxUSE_GLCANVAS
    #error "OpenGL required: set wxUSE_GLCANVAS to 1 and rebuild the library"
#endif

// CRITICAL: Include GLEW first, before any other GL headers!
#ifdef _WIN32
#define GLEW_STATIC
#include <GL/glew.h>
#include <windows.h>
#endif

#include "MarchingCubesApp.h"
#include <iostream>
#include <cmath>

using namespace std;

#ifdef _WIN32

#include <fstream>
#include <sstream>

#endif

#define USE_SHADERS
static std::string texname="rock";

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Add this helper function after the includes
GLuint LoadTextureFromFile(const std::string& filename) {
    //std::cout << "Attempting to load texture: " << filename << std::endl;
    
    // Check if file exists using standard C++
    std::ifstream testFile(filename);
    if (!testFile.good()) {
        std::cerr << "File does not exist or cannot be opened: " << filename << std::endl;
        return 0;
    }
    testFile.close();
    
    wxImage image(filename, wxBITMAP_TYPE_ANY);
    if (!image.IsOk()) {
        std::cerr << "wxImage failed to load: " << filename << std::endl;
        return 0;
    }
    
    std::cout << "Image loaded successfully: " << image.GetWidth() << "x" 
              << image.GetHeight() << std::endl;
    
    // Flip vertically (OpenGL expects bottom-left origin)
    image = image.Mirror(false);
    
    int width = image.GetWidth();
    int height = image.GetHeight();
    unsigned char* data = image.GetData();
    
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, 
                 GL_RGB, GL_UNSIGNED_BYTE, data);
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    glGenerateMipmap(GL_TEXTURE_2D);
    
    std::cout << "Texture uploaded to GPU (ID: " << texID << ")" << std::endl;
    
    return texID;
}
// Generate a simple procedural rock texture
GLuint GenerateProceduralRockTexture(int size = 256) {
    std::vector<unsigned char> data(size * size * 3);
    
    // Create a simple noise pattern
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            int idx = (y * size + x) * 3;
            
            // Base gray color with some variation
            float noise = (rand() % 100) / 100.0f * 0.3f + 0.4f;
            unsigned char gray = (unsigned char)(noise * 255);
            
            data[idx + 0] = gray;      // R
            data[idx + 1] = gray;      // G
            data[idx + 2] = gray;      // B
        }
    }
    
    GLuint texID;
    glGenTextures(1, &texID);
    glBindTexture(GL_TEXTURE_2D, texID);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, 
                 GL_RGB, GL_UNSIGNED_BYTE, data.data());
    
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    glGenerateMipmap(GL_TEXTURE_2D);
    
    std::cout << "Generated procedural rock texture (" << size << "x" << size << ")" << std::endl;
    
    return texID;
}
//************************************************************
// MeshVBO Implementation
//************************************************************

void MeshVBO::cleanup() {
    if (vbo > 0) {
        glDeleteBuffers(1, &vbo);
        vbo = 0;
    }
    if (ibo > 0) {
        glDeleteBuffers(1, &ibo);
        ibo = 0;
    }
    vertexCount = 0;
    indexCount = 0;
}

void MeshVBO::upload(const std::vector<GLVertex>& vertices) {
    cleanup();
    
    if (vertices.empty()) return;
    
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 
                vertices.size() * sizeof(GLVertex),
                vertices.data(), 
                GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    
    vertexCount = vertices.size();
    useIndexing = false;
}

void MeshVBO::uploadIndexed(const std::vector<GLVertex>& vertices,
                           const std::vector<unsigned int>& indices) {
    cleanup();
    
    if (vertices.empty() || indices.empty()) return;
 
    // Upload vertices
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, 
                vertices.size() * sizeof(GLVertex),
                vertices.data(), 
                GL_STATIC_DRAW);
    
    // Upload indices
    glGenBuffers(1, &ibo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                indices.size() * sizeof(unsigned int),
                indices.data(),
                GL_STATIC_DRAW);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    
    vertexCount = vertices.size();
    indexCount = indices.size();
    useIndexing = true;
}

void MeshVBO::render() {
    if (vbo == 0) return;

    // Safety check - if functions aren't loaded, don't crash
    if (!glBindBuffer || !glEnableClientState || !glVertexPointer) {
        std::cerr << "ERROR: VBO functions not available, skipping render" << std::endl;
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    
    // Enable vertex arrays
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    
    // Set pointers
    glVertexPointer(3, GL_FLOAT, sizeof(GLVertex), (void*)0);
    glNormalPointer(GL_FLOAT, sizeof(GLVertex), (void*)(3 * sizeof(float)));
    
    if (useIndexing && ibo > 0) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    } else {
        glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    }
    
    // Disable vertex arrays
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

//************************************************************
// VertexIndexBuilder Implementation
//************************************************************

void VertexIndexBuilder::addTriangle(const GLTriangle& tri) {
    for (int i = 0; i < 3; i++) {
        uint64_t hash = hashVertex(tri.v[i]);
        auto it = vertexMap.find(hash);
        
        if (it != vertexMap.end()) {
            // Vertex exists, accumulate normal for smooth shading
            unsigned int idx = it->second;
            vertices[idx].nx += tri.v[i].nx;
            vertices[idx].ny += tri.v[i].ny;
            vertices[idx].nz += tri.v[i].nz;
            indices.push_back(idx);
        } else {
            // New vertex
            unsigned int idx = vertices.size();
            vertices.push_back(tri.v[i]);
            vertexMap[hash] = idx;
            indices.push_back(idx);
        }
    }
}

void VertexIndexBuilder::normalizeNormals() {
    for (auto& v : vertices) {
        float len = sqrt(v.nx*v.nx + v.ny*v.ny + v.nz*v.nz);
        if (len > 0.001f) {
            v.nx /= len;
            v.ny /= len;
            v.nz /= len;
        }
    }
}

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
	EVT_CHECKBOX(ID_CULL_FLOATERS, MainFrame::OnCullFloaters)
    EVT_CHECKBOX(ID_LIGHTING, MainFrame::OnLighting)
    EVT_CHECKBOX(ID_SMOOTH_NORMALS, MainFrame::OnSmoothNormals)
    EVT_CHOICE(ID_FIELD_TYPE, MainFrame::OnFieldType)
	EVT_CHOICE(ID_SCENE_TYPE, MainFrame::OnSceneType)
	EVT_CHOICE(ID_RESOLUTION, MainFrame::OnResolution)
    EVT_UPDATE_UI(ID_WIREFRAME, MainFrame::OnUpdateWireframe)
	EVT_UPDATE_UI(ID_CULL_FLOATERS, MainFrame::OnUpdateCullFloaters)
    EVT_UPDATE_UI(ID_LIGHTING, MainFrame::OnUpdateLighting)
    EVT_UPDATE_UI(ID_SMOOTH_NORMALS, MainFrame::OnUpdateSmoothNormals)
	EVT_COMMAND_SCROLL_THUMBTRACK(ID_ISO_VALUE, MainFrame::OnIsoValueChange)
	EVT_COMMAND_SCROLL_THUMBRELEASE(ID_ISO_VALUE, MainFrame::OnIsoValueRelease)
	EVT_COMMAND_SCROLL_CHANGED(ID_ISO_VALUE, MainFrame::OnIsoValueRelease)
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
    
    // Scene type selection
    wxStaticText *sceneLabel = new wxStaticText(this, -1, _T("Scene:"));
    m_sceneType = new wxChoice(this, ID_SCENE_TYPE);
    m_sceneType->Append(_T("Single"));
    m_sceneType->Append(_T("Multiple"));
    m_sceneType->Append(_T("Grid"));
    m_sceneType->SetSelection(2);
    
    // Field type selection
    wxStaticText *fieldLabel = new wxStaticText(this, -1, _T("Field:"));
    m_fieldType = new wxChoice(this, ID_FIELD_TYPE);
    m_fieldType->Append(_T("Sphere"));
    m_fieldType->Append(_T("Cube"));
    m_fieldType->Append(_T("Noisy Sphere"));
    m_fieldType->Append(_T("Terrain"));
    m_fieldType->SetSelection(3);

    // ISO value slider
    wxStaticText *isoLabel = new wxStaticText(this, -1, _T("ISO:"));
    m_isoValue = new wxSlider(this, ID_ISO_VALUE, 0, -100, 100, 
        wxDefaultPosition, wxSize(100, 25));

    m_isoValueText = new wxStaticText(this, -1, _T("0.00"), 
        wxDefaultPosition, wxSize(40, 25), wxALIGN_LEFT);
        
    // Resolution control
    wxStaticText *resLabel = new wxStaticText(this, -1, _T("Detail:"));
    m_resolution = new wxChoice(this, ID_RESOLUTION);
    m_resolution->Append(_T("Very Low"));
    m_resolution->Append(_T("Low"));
    m_resolution->Append(_T("Medium"));
    m_resolution->Append(_T("High"));
    m_resolution->Append(_T("Very High"));
    m_resolution->SetSelection(1);
    
    m_cullFloaters = new wxCheckBox(this, ID_CULL_FLOATERS, _T("Cull Floaters"), 
        wxDefaultPosition, wxSize(100, 25));

    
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
    mcRowSizer->Add(m_isoValueText, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(resLabel, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_resolution, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
    mcRowSizer->Add(m_cullFloaters, 0, wxALIGN_CENTER_VERTICAL | wxALL, 3);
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
    
    m_canvas->m_type=MarchingCubes::TERRAIN_GRID;
    MarchingCubes::scene_type=MarchingCubes::TERRAIN_GRID;
    m_running = false;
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

void MainFrame::OnCullFloaters(wxCommandEvent &event) {
	m_canvas->SetCullFloaters(event.IsChecked());
	m_canvas->SetFocus();
	m_canvas->Refresh();
}

void MainFrame::OnWireframe(wxCommandEvent& event)
{
    m_canvas->SetWireframe(event.IsChecked());
    m_canvas->SetFocus();
    m_canvas->Refresh();
}

void MainFrame::OnLighting(wxCommandEvent& event)
{
    m_canvas->SetLighting(event.IsChecked());
    m_canvas->SetFocus();
    m_canvas->Refresh();
}

void MainFrame::OnSmoothNormals(wxCommandEvent& event)
{
    m_canvas->SetSmoothNormals(event.IsChecked());
    m_canvas->SetFocus();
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
    m_canvas->SetFocus();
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
        case 2: type = MarchingCubes::TERRAIN_GRID; break;
    }
    m_canvas->SetSceneType(type);
    m_canvas->MakeDisplayList();
    m_canvas->SetFocus();
    m_canvas->Refresh();
}

void MainFrame::OnResolution(wxCommandEvent& event)
{
    int resolutionValues[] = {2, 4, 8, 16, 32};
    int selection = event.GetSelection();
    
    if (selection >= 0 && selection < 5) {
        m_canvas->SetResolution(resolutionValues[selection]);
    }
    m_canvas->SetFocus();
}

void MainFrame::OnUpdateCullFloaters(wxUpdateUIEvent& event)
{
    event.Check(m_canvas->CullFloaters());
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

void MainFrame::OnIsoValueChange(wxScrollEvent& event)
{
    float isoValue = (float)m_isoValue->GetValue() / 100.0f;
    m_isoValueText->SetLabel(wxString::Format(_T("%.2f"), isoValue));
}

void MainFrame::OnIsoValueRelease(wxScrollEvent& event)
{
    float isoValue = (float)m_isoValue->GetValue() / 100.0f;
    m_isoValueText->SetLabel(wxString::Format(_T("%.2f"), isoValue));
    m_canvas->SetIsoValue(isoValue);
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
	EVT_KEY_DOWN(GLCanvas::OnKeyDown)
END_EVENT_TABLE()

GLCanvas::GLCanvas(wxWindow *parent, wxWindowID id, const wxPoint& pos, 
    const wxSize& size, long style, const wxString& name)
    : wxGLCanvas(parent, id, pos, size, style | wxFULL_REPAINT_ON_RESIZE | wxWANTS_CHARS, name, attributeList)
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
    m_cullFloaters=true;
    m_lighting = true;
    m_smoothNormals = false;
    
    // Performance tracking
    m_frameCount = 0;
    m_frameRate = 0.0;
    m_elapsedTime = 0.0;
    
    // Initialize OpenGL context
    m_context = new wxGLContext(this);
    
    // Initialize mesh objects
    m_useMarchingCubes = true;
    m_baseResolution = 4.0f;
    
    // Initialize MarchingCubes parameters
    m_fieldType = MarchingCubes::TERRAIN;
    m_isoValue = 0.0f;
    m_resolution = 8;
    m_objectCenter = Vector3(0, 0, 0);
    m_objectSize = Vector3(4, 4, 4);
    
    // Initialize MarchingCubes scene
    m_scene = std::unique_ptr<MarchingCubesScene>(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0.0f, 0.0f, 8.0f));
    
    // Initialize running state
    m_running = false;
    m_timerInterval = 16;
    
    ShaderProgram m_phongShader;
    m_useShaders = false;
    m_useTriplanar = true;
    m_texture = 0;
    
    m_accumulatedPaintTime = 0;
    m_trackingPaintTime = false;
}

GLCanvas::~GLCanvas()
{
    if (m_context)
    {
        SetCurrent(*m_context);
        // VBO cleanup is automatic in MeshVBO destructor
        delete m_context;
    }
}

void GLCanvas::InitGL()
{
    SetCurrent(*m_context);
    
#ifdef _WIN32
    GLenum err = glewInit();
    if (err != GLEW_OK) {
        std::cerr << "GLEW initialization failed: " << glewGetErrorString(err) << std::endl;
        return;
    }
    std::cout << "GLEW initialized successfully" << std::endl;
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
#endif

    wxInitAllImageHandlers();
    
	if (m_phongShader.loadFromFiles("shaders/phong.vert",
			"shaders/phong.frag")) {
		m_useShaders = true;
		std::cout << "Phong shaders loaded!" << std::endl;
	} else {
		m_useShaders = false;
		std::cout << "Phong shaders failed, using fixed pipeline" << std::endl;
	}

	// Load Triplanar shaders
	if (m_triplanarShader.loadFromFiles("shaders/triplanar.vert", "shaders/triplanar.frag")) {
	    std::cout << "Triplanar shaders loaded!" << std::endl;
	    
	    // Try to load rock texture from file
	    m_texture = LoadTextureFromFile("textures/"+texname+".jpg");
	    if (m_texture == 0) {
	        m_texture = LoadTextureFromFile("textures/"+texname+".png");
	    }
	    if (m_texture == 0) {
	        m_texture = LoadTextureFromFile("textures/"+texname+".bmp");
	    }
	    
	    // If file loading failed, generate procedural texture
	    if (m_texture == 0) {
	        std::cout << "Generating procedural texture..." << std::endl;
	        m_texture = GenerateProceduralRockTexture(256);
	    }
	    
	    if (m_texture != 0) {
	        std::cout << "Rock texture ready (ID: " << m_texture << ")" << std::endl;
	        m_useTriplanar = true;  // Enable triplanar by default
	    }
	} else {
	    std::cout << "Triplanar shaders failed to load" << std::endl;
	}
	if (m_unlitShader.loadFromFiles("shaders/unlit.vert", "shaders/unlit.frag")) {
	    std::cout << "Unlit shader loaded!" << std::endl;
	} else {
	    std::cout << "Unlit shader failed to load" << std::endl;
	}
	glClearColor(0.4f, 0.5f, 0.7f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    
    SetupLighting();
    CreateCube();
    
    
    const GLubyte *version = glGetString(GL_VERSION);
    cout << "OpenGL Version: " << version << endl;
    
    RebuildScene();
    
    m_stopwatch.Start();
}

void GLCanvas::SetupLighting()
{
    GLfloat lightPos[] = {5.0f, 5.0f, 10.0f, 1.0f};
    GLfloat lightAmb[] = {0.2f, 0.2f, 0.2f, 1.0f};
    GLfloat lightDif[] = {0.8f, 0.8f, 0.8f, 1.0f};
    GLfloat lightSpec[] = {1.0f, 1.0f, 1.0f, 1.0f};
    
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpec);
    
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
    
    if (m_cameraMode == FPS) {
        gluPerspective(60.0, 1.0/aspect, 0.01, 200.0);
    } else {
        glFrustum(-1.0 * m_zoom, 1.0 * m_zoom, -aspect * m_zoom, aspect * m_zoom, 1.0, 100.0);
    }
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void GLCanvas::MakeDisplayList() {
    if (m_useMarchingCubes) {
        // Build indexed vertex buffer for better performance
        VertexIndexBuilder builder;
        
        for (const GLTriangle& tri : m_marchingCubesMesh) {
            builder.addTriangle(tri);
        }
        
        if (m_smoothNormals) {
            builder.normalizeNormals();
        }
        
        // Upload to VBO with indexing
        m_meshVBO.uploadIndexed(builder.getVertices(), builder.getIndices());
        
        std::cout << "VBO created: " << builder.getVertexCount() << " vertices, " 
                  << builder.getTriangleCount() << " triangles (indexed)" << std::endl;
        
        // Show compression ratio
        size_t originalVerts = m_marchingCubesMesh.size() * 3;
        if (builder.getVertexCount() > 0) {
            float compression = (float)originalVerts / builder.getVertexCount();
            std::cout << "Vertex reuse: " << compression << "x reduction ("
                      << originalVerts << " -> " << builder.getVertexCount() << ")" << std::endl;
        }
    } else {
        // For test mesh, just upload directly without indexing
        std::vector<GLVertex> vertices;
        vertices.reserve(m_testMesh.size() * 3);
        
        for (const GLTriangle& tri : m_testMesh) {
            vertices.push_back(tri.v[0]);
            vertices.push_back(tri.v[1]);
            vertices.push_back(tri.v[2]);
        }
        
        m_meshVBO.upload(vertices);
    }
}

void GLCanvas::CreateCube()
{
    m_testMesh.clear();
    
    float size = 2.0f;
    GLVertex vertices[8] = {
        GLVertex(-size, -size, -size, 0, 0, 0),
        GLVertex( size, -size, -size, 0, 0, 0),
        GLVertex( size,  size, -size, 0, 0, 0),
        GLVertex(-size,  size, -size, 0, 0, 0),
        GLVertex(-size, -size,  size, 0, 0, 0),
        GLVertex( size, -size,  size, 0, 0, 0),
        GLVertex( size,  size,  size, 0, 0, 0),
        GLVertex(-size,  size,  size, 0, 0, 0)
    };
    
    struct Face {
        int v1, v2, v3;
        float nx, ny, nz;
    };
    
    Face faces[12] = {
        {4, 5, 6,  0, 0, 1}, {4, 6, 7,  0, 0, 1},
        {1, 0, 3,  0, 0, -1}, {1, 3, 2,  0, 0, -1},
        {0, 4, 7,  -1, 0, 0}, {0, 7, 3,  -1, 0, 0},
        {5, 1, 2,  1, 0, 0}, {5, 2, 6,  1, 0, 0},
        {3, 7, 6,  0, 1, 0}, {3, 6, 2,  0, 1, 0},
        {0, 1, 5,  0, -1, 0}, {0, 5, 4,  0, -1, 0}
    };
    
    for (int i = 0; i < 12; i++)
    {
        GLTriangle tri;
        tri.v[0] = vertices[faces[i].v1];
        tri.v[1] = vertices[faces[i].v2];
        tri.v[2] = vertices[faces[i].v3];
        
        for (int j = 0; j < 3; j++)
        {
            tri.v[j].nx = faces[i].nx;
            tri.v[j].ny = faces[i].ny;
            tri.v[j].nz = faces[i].nz;
        }
        
        m_testMesh.push_back(tri);
    }
}

// END OF PART 2
// MarchingCubesApp.cpp - PART 3 of 4
// Lines 801-1200: GLCanvas methods continued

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
    if (m_meshVBO.getVBO() == 0) return;
    
    if (m_useShaders) {
        ShaderProgram* activeShader = nullptr;
        
        // Choose shader based on lighting state
        if (!m_lighting) {
            // Lighting disabled - use unlit shader
            SetupUnlitUniforms();
            activeShader = &m_unlitShader;
        } else if (m_useTriplanar && m_texture != 0) {
            // Lighting enabled - use triplanar
            SetupTriplanarUniforms();
            activeShader = &m_triplanarShader;
        } else {
            // Lighting enabled - use phong
            SetupShaderUniforms();
            activeShader = &m_phongShader;
        }
        
        // Render with chosen shader
        glBindBuffer(GL_ARRAY_BUFFER, m_meshVBO.getVBO());
        
        GLint posLoc = activeShader->getAttributeLocation("position");
        GLint normLoc = activeShader->getAttributeLocation("normal");
        
        glEnableVertexAttribArray(posLoc);
        if (normLoc >= 0) {
            glEnableVertexAttribArray(normLoc);
        }
        
        glVertexAttribPointer(posLoc, 3, GL_FLOAT, GL_FALSE, sizeof(GLVertex), (void*)0);
        if (normLoc >= 0) {
            glVertexAttribPointer(normLoc, 3, GL_FLOAT, GL_FALSE, sizeof(GLVertex), (void*)(3 * sizeof(float)));
        }
        
        if (m_meshVBO.isIndexed()) {
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_meshVBO.getIBO());
            glDrawElements(GL_TRIANGLES, m_meshVBO.getIndexCount(), GL_UNSIGNED_INT, 0);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        } else {
            glDrawArrays(GL_TRIANGLES, 0, m_meshVBO.getVertexCount());
        }
        
        glDisableVertexAttribArray(posLoc);
        if (normLoc >= 0) {
            glDisableVertexAttribArray(normLoc);
        }
        
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        activeShader->unuse();
    } else {
        m_meshVBO.render();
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

void GLCanvas::SetCullFloaters(bool cullfloaters)
{
	std::cout<<"cull floaters="<<cullfloaters<<std::endl;
	m_cullFloaters = cullfloaters;
	if (m_scene){
		m_scene->invalidate();
 	}
	RebuildScene();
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
    MarchingCubes::field_type = m_fieldType;
    
    // Invalidate all patch caches
    if (m_scene) {
		m_scene->invalidate();
    }
}

void GLCanvas::SetIsoValue(float value)
{
    m_isoValue = value;
    MarchingCubes::isoLevel = value;
    
    // Invalidate all patch caches
    if (m_scene) {
		m_scene->invalidate();
    }
    
    RebuildScene();
}
void GLCanvas::SetResolution(int resolution)
{
    m_baseResolution = (float)resolution;
    MarchingCubes::baseResolution = m_baseResolution;
    
    if (m_scene) {
		m_scene->invalidate();
    }

    if (m_type == MarchingCubes::TERRAIN_GRID
            && MarchingCubes::field_type == MarchingCubes::TERRAIN) {
        LODCalculator::s_terrainDetailScale = 0.5f + (resolution - 2) / 30.0f * 1.5f;
        std::cout << "Terrain detail scale: "
                << LODCalculator::s_terrainDetailScale << std::endl;
        
        if (m_cameraMode == FPS && m_scene) {
            LODCalculator::resetStats();
            MarchingCubes::generationStats.reset();
            
            // Force regeneration of all patches with new detail level
            m_scene->updateTerrainIncremental(m_fpsPosition, m_fpsYaw, m_fpsPitch,
                                             m_lastTerrainPosition, m_lastTerrainYaw, m_lastTerrainPitch,
                                             LODCalculator::s_fovHorizontal,
                                             LODCalculator::s_nearDist,
                                             LODCalculator::s_farDist);
            
            int patchCount = m_scene->getObjectNames().size();
            if (patchCount > 0) {
                auto mcTriangles = m_scene->generateScene();
                ConvertMarchingCubesTriangles(mcTriangles);
                MakeDisplayList();
                LODCalculator::printStats(patchCount);
                MarchingCubes::generationStats.print();
            }
            
            Refresh();
            return;
        }
    }
    
    RebuildScene();
}
void GLCanvas::GenerateMarchingCubesMesh()
{
	if (m_scene) {
		m_scene->invalidate();
	}
    MakeDisplayList();
    Refresh();
}

void GLCanvas::SaveMeshToOBJ(const wxString& filename)
{
    if (!m_useMarchingCubes || m_marchingCubesMesh.empty())
    {
        wxMessageBox(_T("No MarchingCubes mesh to save!"), _T("Error"));
        return;
    }
    
    std::string stdFilename(filename.mb_str());
    
    if (m_scene)
    {
        m_scene->saveScene(stdFilename, false);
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
    
    if (m_type == MarchingCubes::TERRAIN_GRID && MarchingCubes::field_type == MarchingCubes::TERRAIN) {
        std::cout<<"MODE=FPS"<<std::endl;
        m_cameraMode = FPS;
    } else {
        std::cout<<"MODE=ORBITAL"<<std::endl;
        m_cameraMode = ORBITAL;
    }
    MarchingCubes::cullFloaters = m_cullFloaters;      
    switch(m_type) {
        case MarchingCubes::SINGLE_OBJECT:
            std::cout<<"Single Object"<<std::endl;
            CreateSingleObjectScene();
            break;
        case MarchingCubes::MULTIPLE_OBJECTS:
            std::cout<<"Multiple Objects"<<std::endl;
            CreateMultiObjectScene();
            break;
        case MarchingCubes::TERRAIN_GRID:
            if(MarchingCubes::field_type==MarchingCubes::TERRAIN)
                CreateCustomScene();
            else
                CreateGridScene();
            break;
    }
    
    auto beforeVBO = std::chrono::high_resolution_clock::now();
    GenerateMarchingCubesMesh();
    auto endTime = std::chrono::high_resolution_clock::now();
    
    auto vboDuration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - beforeVBO);
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
    
    // Note: CreateCustomScene already printed patch+mesh timing, just add VBO time
    std::cout << "VBO upload:       " << (vboDuration.count() / 1000.0) << " ms" << std::endl;
     
    updatePerformanceDisplay(duration.count(), m_marchingCubesMesh.size());
}
void GLCanvas::CreateSingleObjectScene()
{
	m_cameraMode = ORBITAL;
	
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
      
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 12));
    
    m_scene->addObject(Vector3(0, 0, -2), Vector3(4, 4, 4), "main_object");
    
    auto mcTriangles = m_scene->generateScene();
    ConvertMarchingCubesTriangles(mcTriangles);
}

void GLCanvas::CreateMultiObjectScene()
{
	m_cameraMode = ORBITAL;
	
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 8));
    
    m_scene->addObject(Vector3(0, 0, -2), Vector3(2, 2, 2), "close");
    m_scene->addObject(Vector3(4, 0, -6), Vector3(2, 2, 2), "medium_right");  
    m_scene->addObject(Vector3(-4, 0, -6), Vector3(2, 2, 2), "medium_left");
    m_scene->addObject(Vector3(0, 4, -10), Vector3(3, 3, 3), "far_up");
    m_scene->addObject(Vector3(0, -4, -10), Vector3(3, 3, 3), "far_down");
    m_scene->addObject(Vector3(6, 2, -14), Vector3(3, 3, 3), "very_far_right");
    m_scene->addObject(Vector3(-6, -2, -18), Vector3(4, 4, 4), "distant");
    
    auto mcTriangles = m_scene->generateScene();
    ConvertMarchingCubesTriangles(mcTriangles);
}

void GLCanvas::CreateGridScene()
{
	m_cameraMode = ORBITAL;
	
    MarchingCubes::setField(m_fieldType);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    MarchingCubes::baseResolution = m_baseResolution;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(Vector3(0, 0, 8));
    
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
    
    auto mcTriangles = m_scene->generateScene();
    ConvertMarchingCubesTriangles(mcTriangles);
}

void GLCanvas::CreateCustomScene()
{
    cout << "Creating terrain grid scene..." << endl;
    
    MarchingCubes::setField(MarchingCubes::TERRAIN);
    MarchingCubes::useSmoothedNormals = m_smoothNormals;
    
    m_cameraMode = FPS;
    m_fpsPosition = Vector3(0, 2, 0);
    m_fpsYaw = 0;
    m_fpsPitch = -5;
    
    m_scene.reset(new MarchingCubesScene());
    m_scene->setViewpoint(m_fpsPosition);
    
    // Stage 1: Patch generation
    auto t1 = std::chrono::high_resolution_clock::now();
    
    LODCalculator::resetStats();
    MarchingCubes::generationStats.reset();
    m_scene->generateTerrainPatches(m_fpsPosition, m_fpsYaw, m_fpsPitch,
                                    LODCalculator::s_fovHorizontal,
                                    LODCalculator::s_nearDist,
                                    LODCalculator::s_farDist);
    
    auto t2 = std::chrono::high_resolution_clock::now();
    double patchTime = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count() / 1e6;
    
    m_lastTerrainYaw = m_fpsYaw;
    m_lastTerrainPitch = m_fpsPitch;
    m_lastTerrainPosition = m_fpsPosition;
    
    // Stage 2: Mesh generation
    auto mcTriangles = m_scene->generateScene();
    ConvertMarchingCubesTriangles(mcTriangles);
    
    auto t3 = std::chrono::high_resolution_clock::now();
    double meshTime = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count() / 1e6;
    
    // Stage 3: VBO upload happens in GenerateMarchingCubesMesh/MakeDisplayList
    // We'll time it in RebuildScene instead
    
    PrintSceneTiming("Initial Scene Generation", patchTime, meshTime, 0);
    LODCalculator::printStats(m_scene->objects.size());
    MarchingCubes::generationStats.print();
    
    cout << "Terrain grid: " << m_marchingCubesMesh.size() << " triangles" << endl;
}

Vector3 GLCanvas::getOpenGLCameraPosition() {
    if (m_cameraMode == FPS) {
        return m_fpsPosition;
    } else {
        float distance = 15.0f / m_zoom;
        float radX = m_viewRotX * M_PI / 180.0f;
        float radY = m_viewRotY * M_PI / 180.0f;
        
        return Vector3(
            distance * sin(radY) * cos(radX),
            distance * sin(radX),
            distance * cos(radY) * cos(radX)
        );
    }
}

void GLCanvas::updatePerformanceDisplay(double buildTimeMs, size_t triangleCount) {
    double buildTimeSeconds = buildTimeMs / 1000.0;  // Convert ms to seconds
    
    size_t memoryMB = 0;
    if (m_scene) {
        auto sceneStats = m_scene->getPerformanceStats();
        memoryMB = sceneStats.totalMemoryMB;
    }
    
    MainFrame* parent = dynamic_cast<MainFrame*>(GetParent());
    if (parent) {
        std::cout << ">>> GLCanvas calling MainFrame::UpdatePerformanceStats with " 
                  << buildTimeSeconds << "s, " << triangleCount << " triangles <<<" << std::endl;
        parent->UpdatePerformanceStats(buildTimeSeconds, memoryMB, triangleCount);
    } else {
        std::cout << ">>> ERROR: GetParent() is not MainFrame! <<<" << std::endl;
    }
}
void GLCanvas::SetupUnlitUniforms() {
    m_unlitShader.use();
    
    float modelView[16], projection[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelView);
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    
    m_unlitShader.setUniform("modelViewMatrix", modelView, 16);
    m_unlitShader.setUniform("projectionMatrix", projection, 16);
    m_unlitShader.setUniform("rockTexture", 0);
    m_unlitShader.setUniform("textureScale", 0.5f);
    
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture);
}

void GLCanvas::SetupShaderUniforms() {
    if (!m_useShaders) return;
    
    m_phongShader.use();
    
    // Get matrices
    float modelView[16], projection[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelView);
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    
    // Calculate normal matrix (transpose of inverse of upper 3x3 modelview)
    // For uniform scaling, we can just use the upper 3x3 directly
    float normalMatrix[9] = {
        modelView[0], modelView[1], modelView[2],
        modelView[4], modelView[5], modelView[6],
        modelView[8], modelView[9], modelView[10]
    };
    
    // Set matrices
    m_phongShader.setUniform("modelViewMatrix", modelView, 16);
    m_phongShader.setUniform("projectionMatrix", projection, 16);
    m_phongShader.setUniform("normalMatrix", normalMatrix, 9);
    
    // Light properties (in eye space)
    float lightPos[3] = {5.0f, 5.0f, 10.0f};
    float lightAmb[3] = {0.08f, 0.08f, 0.08f};  // Very dark shadows
    float lightDiff[3] = {1.5f, 1.5f, 1.5f};     // Bright highlights
    float lightSpec[3] = {1.0f, 1.0f, 1.0f};
    
    m_phongShader.setUniform("lightPosition", lightPos, 3);
    m_phongShader.setUniform("lightAmbient", lightAmb, 3);
    m_phongShader.setUniform("lightDiffuse", lightDiff, 3);
    m_phongShader.setUniform("lightSpecular", lightSpec, 3);
    
    // Material properties
    float matAmb[3] = {0.3f, 0.3f, 0.3f};
    float matDiff[3] = {0.7f, 0.7f, 0.7f};
    float matSpec[3] = {0.5f, 0.5f, 0.5f};
    
    m_phongShader.setUniform("materialAmbient", matAmb, 3);
    m_phongShader.setUniform("materialDiffuse", matDiff, 3);
    m_phongShader.setUniform("materialSpecular", matSpec, 3);
    m_phongShader.setUniform("materialShininess", 50.0f);
}
void GLCanvas::SetupTriplanarUniforms() {
    if (!m_useShaders || !m_useTriplanar) return;
    
    m_triplanarShader.use();
    
    // Get matrices
    float modelView[16], projection[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelView);
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    
    // Calculate normal matrix
    float normalMatrix[9] = {
        modelView[0], modelView[1], modelView[2],
        modelView[4], modelView[5], modelView[6],
        modelView[8], modelView[9], modelView[10]
    };
    
    // Set matrices
    m_triplanarShader.setUniform("modelViewMatrix", modelView, 16);
    m_triplanarShader.setUniform("projectionMatrix", projection, 16);
    m_triplanarShader.setUniform("normalMatrix", normalMatrix, 9);
    
    // Light properties (same as Phong)
    float lightPos[3] = {5.0f, 5.0f, 10.0f};
    float lightAmb[3] = {0.7f, 0.7f, 0.7f};
    float lightDiff[3] = {1.6f, 1.6f, 1.6f};
    float lightSpec[3] = {1.0f, 1.0f, 1.0f};
    
    m_triplanarShader.setUniform("lightPosition", lightPos, 3);
    m_triplanarShader.setUniform("lightAmbient", lightAmb, 3);
    m_triplanarShader.setUniform("lightDiffuse", lightDiff, 3);
    m_triplanarShader.setUniform("lightSpecular", lightSpec, 3);
    
    // Material properties
    float matAmb[3] = {0.3f, 0.3f, 0.3f};
    float matDiff[3] = {0.8f, 0.8f, 0.8f};
    float matSpec[3] = {0.5f, 0.5f, 0.5f};
    
    m_triplanarShader.setUniform("materialAmbient", matAmb, 3);
    m_triplanarShader.setUniform("materialDiffuse", matDiff, 3);
    m_triplanarShader.setUniform("materialSpecular", matSpec, 3);
    m_triplanarShader.setUniform("materialShininess", 50.0f);
    
    // Texture parameters
    m_triplanarShader.setUniform("rockTexture", 0);  // Texture unit 0
    m_triplanarShader.setUniform("textureScale", 0.5f);  // Adjust this to scale texture
     
    // Bump mapping parameters (add these)
    m_triplanarShader.setUniform("bumpScale", 0.3f);
   
    Vector3 camPos = getOpenGLCameraPosition();
    float camPosArray[3] = {camPos.x, camPos.y, camPos.z};
    m_triplanarShader.setUniform("cameraPosition", camPosArray, 3);
    
    // Bind the rock texture to texture unit 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_texture);
}
void GLCanvas::PrintSceneTiming(const std::string& context, 
                               double patchTime, double meshTime, double vboTime) {
    double total = patchTime + meshTime + vboTime;
    
    std::cout << "\n=== " << context << " ===" << std::endl;
    std::cout << "Patch add/remove: " << (patchTime * 1000) << " ms (" 
              << (patchTime/total*100) << "%)" << std::endl;
    std::cout << "Mesh generation:  " << (meshTime * 1000) << " ms (" 
              << (meshTime/total*100) << "%)" << std::endl;
    std::cout << "VBO upload:       " << (vboTime * 1000) << " ms (" 
              << (vboTime/total*100) << "%)" << std::endl;
    std::cout << "TOTAL:            " << (total * 1000) << " ms" << std::endl;
}

void GLCanvas::OnPaint(wxPaintEvent& WXUNUSED(event))
{
    auto paintStart = std::chrono::high_resolution_clock::now();
    
    wxPaintDC dc(this);
    if (!GetContext()) return;
    SetCurrent(*m_context);
    
    static bool initialized = false;
    if (!initialized) {
        InitGL();
        initialized = true;
        return;
    }
    
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    
    int width, height;
    GetClientSize(&width, &height);
    GLfloat aspect = (GLfloat)width / (GLfloat)height;
    
    if (m_cameraMode == FPS) {
        gluPerspective(60.0, aspect, 0.1, 200.0);
    } else {
        GLfloat aspectInv = (GLfloat)height / (GLfloat)width;
        glFrustum(-1.0 * m_zoom, 1.0 * m_zoom, -aspectInv * m_zoom, aspectInv * m_zoom, 5.0, 100.0);
    }
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    
    if (m_cameraMode == ORBITAL) {
        glTranslatef(0.0f, 0.0f, -15.0f);
        glRotatef((float)m_viewRotX, 1.0f, 0.0f, 0.0f);
        glRotatef((float)m_viewRotY, 0.0f, 1.0f, 0.0f);
    } else {
        glRotatef(m_fpsPitch, 1.0f, 0.0f, 0.0f);
        glRotatef(m_fpsYaw, 0.0f, 1.0f, 0.0f);
        glTranslatef(-m_fpsPosition.x, -m_fpsPosition.y, -m_fpsPosition.z);
    }
    
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    if (m_lighting)
        glEnable(GL_LIGHTING);
    else
        glDisable(GL_LIGHTING);
    
    auto renderStart = std::chrono::high_resolution_clock::now();
    RenderMesh();
    auto renderEnd = std::chrono::high_resolution_clock::now();
    
    auto swapStart = std::chrono::high_resolution_clock::now();
    SwapBuffers();
    auto swapEnd = std::chrono::high_resolution_clock::now();
    
    auto paintEnd = std::chrono::high_resolution_clock::now();
    
    double renderTime = std::chrono::duration_cast<std::chrono::microseconds>(renderEnd - renderStart).count() / 1000.0;
    double swapTime = std::chrono::duration_cast<std::chrono::microseconds>(swapEnd - swapStart).count() / 1000.0;
    double totalPaintTime = std::chrono::duration_cast<std::chrono::microseconds>(paintEnd - paintStart).count() / 1000.0;
    
    // Accumulate paint time if tracking
    if (m_trackingPaintTime) {
        m_accumulatedPaintTime += totalPaintTime;
    }
    
    //std::cout << "=== OnPaint() === RenderMesh: " << renderTime << " ms, SwapBuffers: " 
    //          << swapTime << " ms, Total: " << totalPaintTime << " ms" << std::endl;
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
        
        if (m_type == MarchingCubes::TERRAIN_GRID && m_cameraMode == FPS) {
            auto frameStart = std::chrono::high_resolution_clock::now();
            
            // Start tracking paint time
            m_accumulatedPaintTime = 0;
            m_trackingPaintTime = true;
            
            auto t1 = std::chrono::high_resolution_clock::now();
            
            LODCalculator::resetStats();
            MarchingCubes::generationStats.reset();
            
            m_scene->updateTerrainIncremental(m_fpsPosition, m_fpsYaw, m_fpsPitch,
                                             m_lastTerrainPosition, m_lastTerrainYaw, m_lastTerrainPitch,
                                             LODCalculator::s_fovHorizontal,
                                             LODCalculator::s_nearDist,
                                             LODCalculator::s_farDist);
            
            auto t2 = std::chrono::high_resolution_clock::now();
            double patchTime = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count() / 1e6;
            
            int patchCount = m_scene->getObjectNames().size();
            if (patchCount > 0) {
                auto mcTriangles = m_scene->generateScene();
                
                // Check if scene actually changed
                    std::vector<std::string> currentPatches = m_scene->getObjectNames();
                    bool sceneChanged = (currentPatches != m_lastPatchList) || 
                                       (mcTriangles.size() != m_lastVBOTriangleCount);
                if(sceneChanged){
					ConvertMarchingCubesTriangles(mcTriangles);
					
					auto t3 = std::chrono::high_resolution_clock::now();
					double meshTime = std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count() / 1e6;
					
					MakeDisplayList();
					
					m_lastPatchList = currentPatches;
					m_lastVBOTriangleCount = mcTriangles.size();
					
					auto t4 = std::chrono::high_resolution_clock::now();
					double vboTime = std::chrono::duration_cast<std::chrono::microseconds>(t4 - t3).count() / 1e6;
					
					PrintSceneTiming("Mouse Rotation", patchTime, meshTime, vboTime);
					LODCalculator::printStats(patchCount);
					MarchingCubes::generationStats.print();
					std::cout << "VBO rebuilt (" << mcTriangles.size() << " triangles)" << std::endl;
                }
                else
                    std::cout << "VBO reused (no changes)" << std::endl;
            }
            
            m_lastTerrainYaw = m_fpsYaw;
            m_lastTerrainPitch = m_fpsPitch;
            m_lastTerrainPosition = m_fpsPosition;
            
            auto beforeRefresh = std::chrono::high_resolution_clock::now();
            
            // Get CPU time before refresh
            auto frameEnd = std::chrono::high_resolution_clock::now();
            auto totalDuration = std::chrono::duration_cast<std::chrono::microseconds>(frameEnd - frameStart);
            double cpuTimeMs = totalDuration.count() / 1000.0;
            
            std::cout << "\n=== Complete Frame Timing ===" << std::endl;
            std::cout << "CPU work (patch+mesh+VBO): " << cpuTimeMs << " ms" << std::endl;
            std::cout << ">>> Calling updatePerformanceDisplay with CPU time: " << cpuTimeMs << " ms <<<" << std::endl;
            
            m_scene->setViewpoint(m_fpsPosition);
            
            // Trigger refresh - this will call OnPaint asynchronously
            Refresh();
            
            // Process events to force paint to happen NOW
            wxYield();
            
            // Now check accumulated paint time
            m_trackingPaintTime = false;
            double totalWithPaints = cpuTimeMs + m_accumulatedPaintTime;
            
            std::cout << "Accumulated paint time: " << m_accumulatedPaintTime << " ms" << std::endl;
            std::cout << ">>> TOTAL (CPU + paints) = " << totalWithPaints << " ms <<<" << std::endl;
            
            // Update UI with complete time
            updatePerformanceDisplay(totalWithPaints, m_marchingCubesMesh.size());
        } else {
            Refresh();
        }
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
        
        if (m_cameraMode == ORBITAL) {
            int width, height;
            GetClientSize(&width, &height);
            
            double thetaY = 360.0 * dx / (double)width;
            double thetaX = -360.0 * dy / (double)height;
            
            m_viewRotX += thetaX;
            m_viewRotY += thetaY;
        } else {
        	m_fpsYaw += dx * 0.3f;
			m_fpsPitch += dy * 0.3f;
			
			// NORMALIZE YAW to 0-360 range
			while (m_fpsYaw >= 360.0f) m_fpsYaw -= 360.0f;
			while (m_fpsYaw < 0.0f) m_fpsYaw += 360.0f;
			
			m_fpsPitch = std::max(-89.0f, std::min(89.0f, m_fpsPitch));
        }
        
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

void GLCanvas::OnKeyDown(wxKeyEvent& event)
{
    if (m_cameraMode != FPS) {
        event.Skip();
        return;
    }
    
    float moveSpeed = 1.0f;
    float radYaw = m_fpsYaw * M_PI / 180.0f;
    Vector3 forward(-sin(radYaw), 0, -cos(radYaw));
    Vector3 right(-forward.z, 0, forward.x);
    
    bool moved = false;
    
    switch(event.GetKeyCode()) {
    
    case WXK_UP:  // Forward
        m_fpsPosition = m_fpsPosition + forward * moveSpeed;
        moved = true;
        break;
        
    case WXK_DOWN:  // Backward
        m_fpsPosition = m_fpsPosition + forward * (-moveSpeed);
        moved = true;
        break;
        
    case WXK_LEFT:  // Strafe left
		m_fpsPosition = m_fpsPosition + right * (-moveSpeed);
		moved = true;
		break;
		
	case WXK_RIGHT:  // Strafe right
		m_fpsPosition = m_fpsPosition + right * moveSpeed;
		moved = true;
		break;
		
	case 'U':  // Move up (altitude)
	case 'u':
		m_fpsPosition.y += moveSpeed;
		if (m_fpsPosition.y > 50.0f) m_fpsPosition.y = 50.0f;
		moved = true;
		break;
		
	case 'D':  // Move down (altitude)
	case 'd':
		m_fpsPosition.y -= moveSpeed;
		if (m_fpsPosition.y < 0.5f) m_fpsPosition.y = 0.5f;
		moved = true;
		break;
		
	default:
		event.Skip();
		return;
    }
    
    if (moved) {
        float heightFactor = std::sqrt(m_fpsPosition.y / 2.0f);
        heightFactor = std::max(0.5f, std::min(3.0f, heightFactor));
        
        LODCalculator::s_nearDist = 3.0f * heightFactor;
        LODCalculator::s_farDist = 50.0f * heightFactor;
        
        Vector3 posChange = m_fpsPosition - m_lastTerrainPosition;
        
        auto t1 = std::chrono::high_resolution_clock::now();
                
		LODCalculator::resetStats();
		MarchingCubes::generationStats.reset();
		
		m_scene->updateTerrainIncremental(m_fpsPosition, m_fpsYaw, m_fpsPitch,
		                                 m_lastTerrainPosition, m_lastTerrainYaw, m_lastTerrainPitch,
		                                 LODCalculator::s_fovHorizontal,
		                                 LODCalculator::s_nearDist,
		                                 LODCalculator::s_farDist);
		
		auto t2 = std::chrono::high_resolution_clock::now();
		double patchTime = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count() / 1e6;
		
		int patchCount = m_scene->getObjectNames().size();
		if (patchCount > 0) {
			auto mcTriangles = m_scene->generateScene();

			// Check if scene actually changed
			std::vector<std::string> currentPatches = m_scene->getObjectNames();
			bool sceneChanged = (currentPatches != m_lastPatchList)|| (mcTriangles.size() != m_lastVBOTriangleCount);
			if (sceneChanged) {

				ConvertMarchingCubesTriangles(mcTriangles);
		        std::cout << "VBO rebuilt (" << mcTriangles.size() << " triangles)" << std::endl;
		        
				auto t3 = std::chrono::high_resolution_clock::now();
				double meshTime = std::chrono::duration_cast<
						std::chrono::microseconds>(t3 - t2).count() / 1e6;

				MakeDisplayList();

				m_lastPatchList = currentPatches;
				m_lastVBOTriangleCount = mcTriangles.size();

				auto t4 = std::chrono::high_resolution_clock::now();
				double vboTime = std::chrono::duration_cast<
						std::chrono::microseconds>(t4 - t3).count() / 1e6;

				PrintSceneTiming("Keyboard Movement", patchTime, meshTime,
						vboTime);
				LODCalculator::printStats(patchCount);
				MarchingCubes::generationStats.print();
			} else
				std::cout << "VBO reused (no changes)" << std::endl;		
		}

		
		m_lastTerrainPosition = m_fpsPosition;
		
		auto totalEnd = std::chrono::high_resolution_clock::now();
		auto totalDuration = std::chrono::duration_cast<std::chrono::microseconds>(totalEnd - t1);
		updatePerformanceDisplay(totalDuration.count() / 1000.0, m_marchingCubesMesh.size());
		
		m_scene->setViewpoint(m_fpsPosition);
		Refresh();
    }
}

