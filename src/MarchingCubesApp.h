#ifndef _MARCHINGCUBES_APP_H_
#define _MARCHINGCUBES_APP_H_

#ifdef _WIN32
#define GLEW_STATIC
#include <GL/glew.h>
#include <windows.h>
#endif

#include <unordered_map>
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

#include <vector>
#include <memory>

// Include MarchingCubes system
#include "Vector3.h"
#include "MarchingCubes.h"
#include "GLShaders.h"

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
    wxCheckBox *m_cullFloaters;
    wxButton *m_start;
    wxButton *m_generateMesh;
    wxButton *m_saveOBJ;
    wxTextCtrl *m_frameRate;
    wxChoice *m_fieldType;
    wxSlider *m_isoValue;
    wxChoice *m_resolution;
    wxBoxSizer *m_topSizer;
    wxChoice *m_sceneType;    
    wxTextCtrl *m_buildTime;
    wxTextCtrl *m_memoryUsage;
    wxTextCtrl *m_triangleCount;
    wxStaticText *m_isoValueText;
    GLCanvas *m_canvas;

public:
    MainFrame(wxFrame *frame, const wxString& title, const wxPoint& pos,
        const wxSize& size, long style = wxDEFAULT_FRAME_STYLE);

    void OnExit(wxCommandEvent& event);
    void OnTimer(wxTimerEvent& event);
    void OnStart(wxCommandEvent& event);
    void OnWireframe(wxCommandEvent& event);
    void OnCullFloaters(wxCommandEvent& event);
    void OnLighting(wxCommandEvent& event);
    void OnSmoothNormals(wxCommandEvent& event);
    void OnGenerateMesh(wxCommandEvent& event);
    void OnSaveOBJ(wxCommandEvent& event);
    void OnFieldType(wxCommandEvent& event);
    void OnResolution(wxCommandEvent& event);
    void OnSceneType(wxCommandEvent& event);
    
    void OnUpdateWireframe(wxUpdateUIEvent& event);
    void OnUpdateCullFloaters(wxUpdateUIEvent& event);
    void OnUpdateLighting(wxUpdateUIEvent& event);
    void OnUpdateSmoothNormals(wxUpdateUIEvent& event);

    void StartTimer();
    void UpdatePerformanceStats(double timeSeconds, size_t memoryMB, size_t triangles);
    void OnIsoValueChange(wxScrollEvent& event);
    void OnIsoValueRelease(wxScrollEvent& event);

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

/* VBO Management Class */
class MeshVBO {
private:
    GLuint vbo;
    GLuint ibo;
    size_t vertexCount;
    size_t indexCount;
    bool useIndexing;
    
public:
    MeshVBO() : vbo(0), ibo(0), vertexCount(0), indexCount(0), useIndexing(false) {}
    
    ~MeshVBO() {
        cleanup();
    }
    
    void cleanup();
    void upload(const std::vector<GLVertex>& vertices);
    void uploadIndexed(const std::vector<GLVertex>& vertices,
                      const std::vector<unsigned int>& indices);
    void render();
    
    size_t getVertexCount() const { return vertexCount; }
    size_t getIndexCount() const { return indexCount; }
    bool isIndexed() const { return useIndexing; }
    
    GLuint getVBO() const { return vbo; }
    GLuint getIBO() const { return ibo; }
};

/* Vertex Indexing Helper */
class VertexIndexBuilder {
private:
    std::vector<GLVertex> vertices;
    std::vector<unsigned int> indices;
    std::unordered_map<uint64_t, unsigned int> vertexMap;
    
    uint64_t hashVertex(const GLVertex& v) {
        int ix = (int)(v.x * 10000.0f);
        int iy = (int)(v.y * 10000.0f);
        int iz = (int)(v.z * 10000.0f);
        return ((uint64_t)(ix & 0x1FFFFF) << 42) |
               ((uint64_t)(iy & 0x1FFFFF) << 21) |
               ((uint64_t)(iz & 0x1FFFFF));
    }
    
public:
    void addTriangle(const GLTriangle& tri);
    void normalizeNormals();
    
    const std::vector<GLVertex>& getVertices() const { return vertices; }
    const std::vector<unsigned int>& getIndices() const { return indices; }
    
    void clear() {
        vertices.clear();
        indices.clear();
        vertexMap.clear();
    }
    
    size_t getVertexCount() const { return vertices.size(); }
    size_t getTriangleCount() const { return indices.size() / 3; }
    size_t getMemoryUsage() const {
        return vertices.size() * sizeof(GLVertex) + 
               indices.size() * sizeof(unsigned int);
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

	float m_lastTerrainYaw;
	float m_lastTerrainPitch;
	Vector3 m_lastTerrainPosition;
	
	// FPS camera state
	Vector3 m_fpsPosition;
	float m_fpsYaw;      // Horizontal rotation
	float m_fpsPitch;    // Vertical rotation
	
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
    bool m_cullFloaters;
    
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
    bool m_useMarchingCubes;
    MeshVBO m_meshVBO;
    float m_baseResolution;  // UI-controlled base resolution
    
    // MarchingCubes parameters
    MarchingCubes::FieldType m_fieldType;
    float m_isoValue;
    int m_resolution;
    Vector3 m_objectCenter;
    Vector3 m_objectSize;

    bool m_useShaders;

    bool m_useTriplanar;
    GLuint m_texture;
    ShaderProgram m_phongShader;
    ShaderProgram m_triplanarShader; 
    ShaderProgram m_unlitShader;
    
    double m_accumulatedPaintTime;
    bool m_trackingPaintTime;
    
    size_t m_lastVBOTriangleCount;
    std::vector<std::string> m_lastPatchList;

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
    void updatePerformanceDisplay(double buildTimeMs, size_t triangleCount);
    Vector3 getOpenGLCameraPosition();
    void SetupShaderUniforms();
    void SetupTriplanarUniforms(); 
    void SetupUnlitUniforms();
    void PrintSceneTiming(const std::string& context, double patchTime, double meshTime, double vboTime);    
    
public:
    int m_timerInterval;
    bool m_running;
    MarchingCubes::SceneType m_type;

    void SetSceneType(MarchingCubes::SceneType type);
    void CreateSingleObjectScene();
    void CreateMultiObjectScene();
    void CreateGridScene();
    void CreateCustomScene();
    void MakeDisplayList();
    void RebuildScene();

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
    void SetCullFloaters(bool cullfloaters);
    void SetLighting(bool lighting);
    void SetSmoothNormals(bool smooth);
    bool IsWireframe() const { return m_wireframe; }
    bool IsLighting() const { return m_lighting; }
    bool IsSmoothNormals() const { return m_smoothNormals; }
    bool CullFloaters() const { return m_cullFloaters; }
    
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
    void OnKeyDown(wxKeyEvent& event);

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
	ID_CULL_FLOATERS,
    TIMER_ID
};

#endif // _MARCHINGCUBES_APP_H_
