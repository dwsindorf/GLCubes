#ifndef MARCHINGCUBES_H
#define MARCHINGCUBES_H

// OpenGL types needed for GLuint
#ifdef _WIN32
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <GL/gl.h>
#endif

#include "Vector3.h"
#include "PerlinNoise.h"
#include "GLShaders.h"
#include <vector>
#include <functional>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <string>
#include <stack>
#include <chrono>
#include <cmath>
#include <map>
#include <set>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define CULL_CUBES
#define CULL_FLOATERS
#define PRINT_CALC_STATS

class MarchingCubes;
class MarchingCubesObject;
struct Cube {
    Vector3 position;
    float size;
    Cube(Vector3 pos, float s);
};

class FastVertexCache {
private:
    uint64_t makeKey(float x, float y, float z);

public:
    int hits, misses;
    std::unordered_map<uint64_t, float> cache;
    std::function<float(float, float, float)> scalarField;

    FastVertexCache();
    float getValue(float x, float y, float z);
    void clear();
    int getCacheSize() const;
    void printStats();
    uint64_t getVertexKey(const Vector3& v);
    void printMemoryUsage();
};

typedef std::function<float(float, float, float)> SurfaceFunction;

// Add near the top with other structs
struct GenerationStats {
    double totalCornerTime = 0;
    double totalMCTime = 0;
    int patchCount = 0;
    
    void reset() {
        totalCornerTime = 0;
        totalMCTime = 0;
        patchCount = 0;
    }
    
    void add(double cornerTime, double mcTime) {
        totalCornerTime += cornerTime;
        totalMCTime += mcTime;
        patchCount++;
    }
    
    void print() {
#ifdef PRINT_CALC_STATS
        double totalTime = totalCornerTime + totalMCTime;
        if (totalTime == 0) return;
        
        std::cout << "\n=== Generation Summary (all patches) ===" << std::endl;
        std::cout << "Patches processed:          " << patchCount << std::endl;
        std::cout << "Corner evaluation (Perlin): " << totalCornerTime << " ms (" 
                  << (totalCornerTime/totalTime*100) << "%)" << std::endl;
        std::cout << "MC processing (geometry):   " << totalMCTime << " ms (" 
                  << (totalMCTime/totalTime*100) << "%)" << std::endl;
        std::cout << "TOTAL:                      " << totalTime << " ms" << std::endl;
        std::cout << "Average per patch:          " << (totalTime/patchCount) << " ms" << std::endl;
#endif
    }
};

// Forward declaration
class ComputeShader;

// GPU batch request structure
struct GPUCornerRequest {
    MarchingCubesObject* object;
    Vector3 minBounds;
    Vector3 maxBounds;
    int gridSizeX, gridSizeY, gridSizeZ;
    int outputOffset;  // Where in GPU buffer to write
};

class GPUPerlinBatch {
private:
    static ComputeShader* s_computeShader;
    static GLuint s_ssbo;
    static bool s_initialized;
    
    std::vector<GPUCornerRequest> requests;
    int totalCorners;
    
public:
    static const int GPU_THRESHOLD = 12;  // Use GPU for resolution >= 12
    
    GPUPerlinBatch();
    ~GPUPerlinBatch();
    
    static bool initialize();
    static void cleanup();
    
    void addRequest(MarchingCubesObject* obj, const Vector3& minBounds, const Vector3& maxBounds,
                   int gridSizeX, int gridSizeY, int gridSizeZ);
    void computeAll();
    void clear();
    
    bool empty() const { return requests.empty(); }
    int getRequestCount() const { return requests.size(); }
};
class MarchingCubes {
protected:
    static const int edgeTable[256];
    static const int triTable[256][16];

    Vector3 interpolateVertex(const Vector3& p1, const Vector3& p2, float val1, float val2, float isolevel);
    void addTriangle(const Vector3& v1, const Vector3& v2, const Vector3& v3, std::vector<Triangle>& triangles);
    void generateTrianglesForCube(int cubeIndex, const Vector3 vertList[12], std::vector<Triangle>& triangles);
public:
 
    static GenerationStats generationStats;
    
    struct CacheStats {
		int totalHits = 0;
		int totalMisses = 0;
		int totalCacheEntries = 0;

		void reset() {
			totalHits = totalMisses = totalCacheEntries = 0;
		}
	};
    
    static CacheStats lastCacheStats;
    static Vector3 currentObjectCenter;
    static float isoLevel;
  
    enum FieldType {
        SPHERE, NOISE, CUBE, TERRAIN, INIT
    };
    enum SceneType {
        SINGLE_OBJECT,
        MULTIPLE_OBJECTS,
        TERRAIN_GRID
    };

    static FieldType field_type;
    static SceneType scene_type;

    static SurfaceFunction field;
    static FastVertexCache cache;
    static bool useSmoothedNormals;
    static FastVertexCache* activeCachePtr;
    static float baseResolution;

    static void setActiveCache(FastVertexCache* cachePtr);
    static void restoreDefaultCache();
    static FastVertexCache& getActiveCache();
    static void clearCache();
    static void setField(FieldType);
    static void printAggregateMemoryUsage();

    std::vector<Triangle> generateMesh(float minX, float maxX, float minY, float maxY, float minZ, float maxZ,
                                      int resolutionX, int resolutionY, int resolutionZ, float cubesize, 
                                      float isolevel = 0.0f,
                                      const std::vector<float>* gpuCornerGrid = nullptr);  // Add this parameter
};

class LODParameters {
public:
    float cubeSize;
    int resolution;
    float effectiveDetail;
    void printStats();
};

class LODCalculator {
private:
    static std::map<int, int> s_lodStats;
    
public:
    static float s_terrainDetailScale;
    static float s_fovHorizontal;
    static float s_nearDist;
    static float s_farDist;
   
    static void resetStats();
    static void recordLOD(int resolution);
    static void printStats(int totalPatches);
    static LODParameters calculateLOD(const Vector3& objectCenter, 
                                         const Vector3& objectSize, 
                                         const Vector3& viewpoint,
                                         int currentResolution = -1); 
};

class MarchingCubesObject {
private:
    Vector3 center;
    Vector3 size;
    std::string name;
    FastVertexCache cache;
    
    std::vector<Triangle> cachedMesh;

    struct ObjectStats {
        int totalMemory = 0;
        int totalCubes = 0;
        int culledCubes = 0;
        int totalVoxels = 0;
        int culledVoxels = 0;
        int components = 0;
        int largest = 0;
        int floaters = 0;
        int removed = 0;
        int trianglesGenerated = 0;
        int treetime = 0;
        int proctime = 0;
        int runtime = 0;
        int savetime = 0;
    };
    
    std::vector<float> gpuCornerGrid;
    std::vector<Cube> subdivideVolume(const Vector3& boundsMin, const Vector3& boundsMax, float cubeSize);
    std::vector<Cube> cullEmptyCubes(const std::vector<Cube>& cubes, float isolevel);
    bool cubeIntersectsSurface(const Cube& cube, float isolevel);
    std::vector<Triangle> generateMeshWithSpatialCulling(const Vector3& boundsMin, const Vector3& boundsMax,
                                                        float cubeSize, int resolution, float isolevel);

public:
    ObjectStats stats;
    LODParameters lod;
	bool meshCacheValid;
    bool useGPUCorners;
	int lastResolution;
	float lastIsoValue;
    MarchingCubes::FieldType lastFieldType;

   // MarchingCubesObject(Vector3 pos, Vector3 sz, std::string nm);
    MarchingCubesObject::MarchingCubesObject(Vector3 pos, Vector3 sz, std::string nm) 
        : center(pos), size(sz), name(nm), 
          meshCacheValid(false), lastResolution(-1), 
          lastIsoValue(0.0f), lastFieldType(MarchingCubes::INIT),
          useGPUCorners(false) {}  // Add this
    
    ~MarchingCubesObject(); 
    std::string getName() const;
    size_t getCacheSize() const;
    Vector3 getCenter() const;
    Vector3 getSize() const;
    const std::vector<Triangle>& generateMesh(const Vector3& viewpoint);
    void keepLargestComponent(std::vector<Triangle>& triangles);
    void floodFillComponent(size_t startTriangle, std::vector<Triangle>& triangles,
                           std::unordered_map<uint64_t, std::vector<size_t>>& vertexToTriangles,
                           std::vector<bool>& visited, std::vector<size_t>& component);
    void generateSmoothNormals(std::vector<Triangle>& triangles);
    void saveOBJWithNormals(std::vector<Triangle>& triangles, const std::string& filename);
    void printStats();
    void resetStats();
    void clearCache();
    void invalidateMeshCache();
    void setCornerGridFromGPU(const std::vector<float>& corners, int sizeX, int sizeY, int sizeZ);
    bool shouldUseGPU(int resolution) const;

};

class MarchingCubesScene {
private:
    struct ScenePerformanceStats {
        double totalBuildTime = 0.0;
        size_t totalMemoryMB = 0;
        int totalTriangles = 0;
        int totalObjects = 0;
    };
    
    struct PatchInfo {
        Vector3 position;
        int lodLevel;
        MarchingCubesObject* object;
    };
    
    std::map<std::string, MarchingCubesObject*> objectMap;
    Vector3 viewpoint;
    std::map<std::pair<int,int>, std::string> m_activePatches;
    size_t m_totalSceneMemory;
    
public:
    std::vector<MarchingCubesObject*> objects;
    MarchingCubesScene() : m_totalSceneMemory(0) {}
    ~MarchingCubesScene();
   
    void setViewpoint(Vector3 vp);
    Vector3 getViewpoint() const;
    void addObject(Vector3 center, Vector3 size, std::string name);
    std::vector<Triangle> generateScene(bool clearCachesAfterEach = true);
    void saveScene(const std::string& filename, bool includeMarkers = true);
    ScenePerformanceStats getPerformanceStats();
    void removeObject(const std::string &name);
    bool hasObject(const std::string &name) const;
    std::vector<std::string> getObjectNames() const;
    void generateTerrainPatches(const Vector3& viewPosition, float yaw,
                                    float fovHorizontal, float nearDist, 
                                    float farDist);
    void updateTerrainIncremental(const Vector3& currentPos, float currentYaw,
                                      const Vector3& lastPos, float lastYaw,
                                      float fovHorizontal, float nearDist,
                                      float farDist);

};

#endif
