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
#include "wx/choice.h"
#include "wx/slider.h"
#include "wx/spinctrl.h"

#ifdef __DARWIN__
    #include <OpenGL/gl.h>
    #include <OpenGL/glu.h>
#else
    #include <GL/gl.h>
    #include <GL/glu.h>
#endif

#include <vector>
#include <memory>

// Include MarchingCubes system
#include "Vector3.h"
#include "MarchingCubes.h"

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
    wxCheckBox *m_smoothNormals;
    wxButton *m_start;
    wxButton *m_generateMesh;
    wxButton *m_saveOBJ;
    wxTextCtrl *m_frameRate;
    wxChoice *m_fieldType;
    wxSlider *m_isoValue;
    wxSpinCtrl *m_resolution;
    wxBoxSizer *m_topSizer;
    wxChoice *m_sceneType;    
    wxTextCtrl *m_buildTime;
    wxTextCtrl *m_memoryUsage;
    wxTextCtrl *m_triangleCount;
    GLCanvas *m_canvas;

public:
    MainFrame(wxFrame *frame, const wxString& title, const wxPoint& pos,
        const wxSize& size, long style = wxDEFAULT_FRAME_STYLE);

    void OnExit(wxCommandEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnStart(wxCommandEvent& event);
    void OnWireframe(wxCommandEvent& event);
    void OnLighting(wxCommandEvent& event);
    void OnSmoothNormals(wxCommandEvent& event);
    void OnGenerateMesh(wxCommandEvent& event);
    void OnSaveOBJ(wxCommandEvent& event);
    void OnFieldType(wxCommandEvent& event);
    void OnIsoValue(wxCommandEvent& event);
    void OnResolution(wxSpinEvent& event);
    void OnSceneType(wxCommandEvent& event);
    
    void OnUpdateWireframe(wxUpdateUIEvent& event);
    void OnUpdateLighting(wxUpdateUIEvent& event);
    void OnUpdateSmoothNormals(wxUpdateUIEvent& event);

    void StartTimer();
    void UpdatePerformanceStats(double timeSeconds, size_t memoryMB, size_t triangles);

private:
    DECLARE_EVENT_TABLE()
};

/* Bridge between MarchingCubes Triangle and OpenGL Vertex */
struct GLVertex
{
    float x, y, z;
    float nx, ny, nz; // normal
    GLVertex(float _x = 0, float _y = 0, float _z = 0, 
           float _nx = 0, float _ny = 0, float _nz = 1) 
        : x(_x), y(_y), z(_z), nx(_nx), ny(_ny), nz(_nz) {}
    
    GLVertex(const Vector3& pos, const Vector3& normal)
        : x(pos.x), y(pos.y), z(pos.z), nx(normal.x), ny(normal.y), nz(normal.z) {}
};

/* OpenGL Triangle structure */
struct GLTriangle
{
    GLVertex v[3];
    GLTriangle() {}
    GLTriangle(const GLVertex& v0, const GLVertex& v1, const GLVertex& v2)
    {
        v[0] = v0; v[1] = v1; v[2] = v2;
    }
    
    // Convert from MarchingCubes Triangle
    GLTriangle(const Triangle& mcTriangle)
    {
        for (int i = 0; i < 3; i++)
        {
            v[i] = GLVertex(mcTriangle.vertices[i], mcTriangle.normal);
        }
    }
};

/* OpenGL Canvas Class with MarchingCubes integration */
class GLCanvas : public wxGLCanvas
{

	enum CameraMode {
		ORBITAL,    // Current mode for objects
		FPS         // First-person for terrain
	};
	CameraMode m_cameraMode;

	std::map<std::pair<int,int>, std::string> m_activePatches;  // (depth, width) -> patch name
	float m_lastTerrainYaw;
	Vector3 m_lastTerrainPosition;
	
	// FPS camera state
	Vector3 m_fpsPosition;
	float m_fpsYaw;      // Horizontal rotation
	float m_fpsPitch;    // Vertical rotation
	
	struct TerrainPatchKey {
		int x, z;
		bool operator<(const TerrainPatchKey &other) const {
			return (x < other.x) || (x == other.x && z < other.z);
		}
	};
    // View parameters
    double m_viewRotX, m_viewRotY, m_viewRotZ;
    double m_zoom;
    
    // Mouse interaction
    int m_prevMouseX, m_prevMouseY;
    bool m_dragging;
    
    // Rendering options
    bool m_wireframe;
    bool m_lighting;
    bool m_smoothNormals;
    
    // Performance tracking
    wxStopWatch m_stopwatch;
    int m_frameCount;
    double m_frameRate;
    double m_elapsedTime;
    
    // OpenGL context
    wxGLContext* m_context;
    
    // Mesh data - both simple test objects and MarchingCubes
    std::vector<GLTriangle> m_testMesh;
    std::vector<GLTriangle> m_marchingCubesMesh;
    GLuint m_displayList;
    bool m_useMarchingCubes;
    float m_baseResolution;  // UI-controlled base resolution
    
    // MarchingCubes parameters
    MarchingCubes::FieldType m_fieldType;
    float m_isoValue;
    int m_resolution;
    Vector3 m_objectCenter;
    Vector3 m_objectSize;
 
    Vector3 m_lastTerrainViewpoint;
    float m_terrainUpdateThreshold;
    std::map<std::pair<int,int>, int> m_patchLODLevels; // Track LOD per patch
    
    // MarchingCubes scene
    std::unique_ptr<MarchingCubesScene> m_scene;
    
    // Private methods
    void InitGL();
    void SetupLighting();
    void SetupViewport(int width, int height);
    void CreateCube();
    void ConvertMarchingCubesTriangles(const std::vector<Triangle>& mcTriangles);
    void RenderMesh();
    void CalculateFrameRate();
    void generateTerrainGrid();
    float calculateTerrainCubeSize(float distance, float targetScreenSize);
    void updatePerformanceDisplay(long buildTimeMs, size_t triangleCount);
    Vector3 getOpenGLCameraPosition();
    bool isPatchInFrustum(const Vector3& patchCenter, float patchSize, const ViewFrustum& frustum);
    ViewFrustum getCurrentViewFrustum();
    bool isPatchVisible(const Vector3& patchCenter, const Vector3& viewpoint);
    void cullInvisiblePatches(const std::set<std::pair<int,int>>& desiredPatches);
    void updatePatchLODs(const Vector3& viewpoint);
    void addNewPatches(const std::set<std::pair<int,int>>& desiredPatches);
    void initializeTerrainTracking();
    void updateTerrainIncremental();
public:
    int m_timerInterval;
    bool m_running;
    
public:
 
    MarchingCubes::SceneType m_type;

    void SetSceneType(MarchingCubes::SceneType type);
    void CreateSingleObjectScene();
    void CreateMultiObjectScene();
    void CreateGridScene();
    void CreateCustomScene();
    void MakeDisplayList();
    void RebuildScene();
    void updateTerrainDynamic();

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
    void SetSmoothNormals(bool smooth);
    bool IsWireframe() const { return m_wireframe; }
    bool IsLighting() const { return m_lighting; }
    bool IsSmoothNormals() const { return m_smoothNormals; }
    
    // MarchingCubes controls
    void SetFieldType(MarchingCubes::FieldType type);
    void SetIsoValue(float value);
    void SetResolution(int resolution);
    void GenerateMarchingCubesMesh();
    void SaveMeshToOBJ(const wxString& filename);
    
    // Toggle between test objects and MarchingCubes
    void UseMarchingCubes(bool use);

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
    ID_SMOOTH_NORMALS,
    ID_START,
    ID_GENERATE_MESH,
    ID_SAVE_OBJ,
    ID_FRAMERATE,
    ID_FIELD_TYPE,
    ID_ISO_VALUE,
    ID_RESOLUTION,
	ID_SCENE_TYPE,
    TIMER_ID
};

#endif // _MARCHINGCUBES_APP_H_
