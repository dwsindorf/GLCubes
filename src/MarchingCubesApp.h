#ifndef _MARCHINGCUBES_APP_H_
#define _MARCHINGCUBES_APP_H_

#include "wx/defs.h"
#include "wx/app.h"
#include "wx/menu.h"
#include "wx/dcclient.h"
#include "wx/glcanvas.h"
#include "wx/timer.h"
#include "wx/checkbox.h"
#include "wx/button.h"
#include "wx/textctrl.h"
#include "wx/stattext.h"
#include "wx/sizer.h"

#ifdef __DARWIN__
    #include <OpenGL/gl.h>
    #include <OpenGL/glu.h>
#else
    #include <GL/gl.h>
    #include <GL/glu.h>
#endif

#include <vector>

// Forward declarations
class GLCanvas;

/* Main Application Class */
class MarchingCubesApp : public wxApp
{
public:
    bool OnInit();
};

/* Main Frame Class */
class MainFrame : public wxFrame
{
    wxTimer m_timer;
    bool m_running;
    wxCheckBox *m_wireframe;
    wxCheckBox *m_lighting;
    wxButton *m_start;
    wxTextCtrl *m_frameRate;
    wxBoxSizer *m_topSizer;
    GLCanvas *m_canvas;

public:
    MainFrame(wxFrame *frame, const wxString& title, const wxPoint& pos,
        const wxSize& size, long style = wxDEFAULT_FRAME_STYLE);

    void OnExit(wxCommandEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnStart(wxCommandEvent& event);
    void OnWireframe(wxCommandEvent& event);
    void OnLighting(wxCommandEvent& event);
    void OnUpdateWireframe(wxUpdateUIEvent& event);
    void OnUpdateLighting(wxUpdateUIEvent& event);

    void StartTimer();

private:
    DECLARE_EVENT_TABLE()
};

/* Vertex structure */
struct Vertex
{
    float x, y, z;
    float nx, ny, nz; // normal
    Vertex(float _x = 0, float _y = 0, float _z = 0, 
           float _nx = 0, float _ny = 0, float _nz = 1) 
        : x(_x), y(_y), z(_z), nx(_nx), ny(_ny), nz(_nz) {}
};

/* Triangle structure */
struct Triangle
{
    Vertex v[3];
    Triangle() {}
    Triangle(const Vertex& v0, const Vertex& v1, const Vertex& v2)
    {
        v[0] = v0; v[1] = v1; v[2] = v2;
    }
};

/* OpenGL Canvas Class - Simplified for ANSI compatibility */
class GLCanvas : public wxGLCanvas
{
    // View parameters
    double m_viewRotX, m_viewRotY, m_viewRotZ;
    double m_zoom;
    
    // Mouse interaction
    int m_prevMouseX, m_prevMouseY;
    bool m_dragging;
    
    // Rendering options
    bool m_wireframe;
    bool m_lighting;
    
    // Performance tracking
    wxStopWatch m_stopwatch;
    int m_frameCount;
    double m_frameRate;
    double m_elapsedTime;
    
    // OpenGL context
    wxGLContext* m_context;
    
    // Test objects
    std::vector<Triangle> m_testMesh;
    GLuint m_displayList;
    
    // Private methods
    void InitGL();
    void SetupLighting();
    void SetupViewport(int width, int height);
    void CreateTestObjects();
    void CreateCube();
    void RenderMesh();
    void CalculateFrameRate();

public:
    int m_timerInterval;
    bool m_running;

    GLCanvas(wxWindow *parent, wxWindowID id = wxID_ANY,
        const wxPoint& pos = wxDefaultPosition,
        const wxSize& size = wxDefaultSize, long style = 0,
        const wxString& name = _T("GLCanvas"));
    
    ~GLCanvas();

    void TimeTick();
    void Reset();
    double GetFrameRate() const { return m_frameRate; }
    
    // Rendering options
    void SetWireframe(bool wireframe);
    void SetLighting(bool lighting);
    bool IsWireframe() const { return m_wireframe; }
    bool IsLighting() const { return m_lighting; }

    // Event handlers
    void OnSize(wxSizeEvent& event);
    void OnPaint(wxPaintEvent& event);
    void OnEraseBackground(wxEraseEvent& event);
    void OnMouseDown(wxMouseEvent& event);
    void OnMouseMove(wxMouseEvent& event);
    void OnMouseUp(wxMouseEvent& event);
    void OnMouseWheel(wxMouseEvent& event);

private:
    DECLARE_EVENT_TABLE()
};

// Control IDs
enum
{
    ID_WIREFRAME = 1000,
    ID_LIGHTING,
    ID_START,
    ID_FRAMERATE,
    TIMER_ID
};

#endif // _MARCHINGCUBES_APP_H_