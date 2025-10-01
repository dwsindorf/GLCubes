#ifndef MARCHINGCUBES_H
#define MARCHINGCUBES_H

#include "Vector3.h"
#include <vector>
#include <functional>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <string>
#include <stack>
#include "PerlinNoise.h"
#include <chrono>
#include <cmath>
#include <map>
#include <set>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define CULL_CUBES
//#define PRINT_STATS
#define CULL_FLOATERS

class MarchingCubes;

struct Cube {
    Vector3 position;
    float size;

    Cube(Vector3 pos, float s) : position(pos), size(s) {}
};

struct ViewFrustum {
    Vector3 position;
    Vector3 forward, right, up;
    float fov, aspect, nearDist, farDist;
    
    bool containsPoint(const Vector3& point) const {
        Vector3 toPoint = point - position;
        
        // Check distance
        float forwardDist = toPoint.x * forward.x + toPoint.y * forward.y + toPoint.z * forward.z;
        if (forwardDist < nearDist || forwardDist > farDist) return false;
        
        // Check horizontal bounds
        float rightDist = toPoint.x * right.x + toPoint.y * right.y + toPoint.z * right.z;
        float maxRight = forwardDist * tan(fov * 0.5f) * aspect;
        if (abs(rightDist) > maxRight) return false;
        
        // Check vertical bounds  
        float upDist = toPoint.x * up.x + toPoint.y * up.y + toPoint.z * up.z;
        float maxUp = forwardDist * tan(fov * 0.5f);
        if (abs(upDist) > maxUp) return false;
        
        return true;
    }
};
class FastVertexCache {
private:
    uint64_t makeKey(float x, float y, float z) {
        float snap = 0.001f;
        int ix = (int)(round(x / snap) * 1000);
        int iy = (int)(round(y / snap) * 1000); 
        int iz = (int)(round(z / snap) * 1000);
        uint64_t key = ((uint64_t)(ix & 0x1FFFFF) << 42) |
                       ((uint64_t)(iy & 0x1FFFFF) << 21) |
                       ((uint64_t)(iz & 0x1FFFFF));
        return key;
    }

public:
    int hits, misses = 0;
    std::unordered_map<uint64_t, float> cache;
    std::function<float(float, float, float)> scalarField;

    FastVertexCache() : hits(0), misses(0) {}

    float getValue(float x, float y, float z) {
        uint64_t key = makeKey(x, y, z);
        auto it = cache.find(key);
        if (it != cache.end()) {
            hits++;
            return it->second;
        }
        misses++;
        float value = scalarField(x, y, z);
        cache[key] = value;
        return value;
    }

    void clear() {
        cache.clear();
        hits = misses = 0;
    }

    int getCacheSize() const {
        return cache.size();
    }

    void printStats() {
        float hitRate = (hits + misses > 0) ? (float)hits / (hits + misses) * 100.0f : 0.0f;
        std::cout << "  FastCache: " << (hits + misses) << " calls, " << hits
                  << " hits, " << misses << " misses (" << hitRate
                  << "% hit rate) Memory: ~" << (getCacheSize() * 12.0) / (1024.0 * 1024.0) << " MB" << std::endl;
    }

    uint64_t getVertexKey(const Vector3& v) {
        return makeKey(v.x, v.y, v.z);
    }

    void printMemoryUsage() {
        size_t entries = cache.size();
        size_t dataSize = entries * (sizeof(uint64_t) + sizeof(float));
        size_t estimatedTotal = dataSize * 2;
        std::cout << "Cache entries: " << entries << std::endl;
        std::cout << "Data size: " << (float)dataSize / (1024 * 1024) << " MB" << std::endl;
        std::cout << "Estimated total: " << (float)estimatedTotal / (1024 * 1024) << " MB" << std::endl;
    }
};

typedef std::function<float(float, float, float)> SurfaceFunction;

class MarchingCubes {
protected:
    static const int edgeTable[256];
    static const int triTable[256][16];

    Vector3 interpolateVertex(const Vector3& p1, const Vector3& p2, float val1, float val2, float isolevel);
    void addTriangle(const Vector3& v1, const Vector3& v2, const Vector3& v3, std::vector<Triangle>& triangles);
    void generateTrianglesForCube(int cubeIndex, const Vector3 vertList[12], std::vector<Triangle>& triangles);

public:
    static Vector3 currentObjectCenter;
    
    enum FieldType {
        SPHERE, NOISE, CUBE, TERRAIN, INIT
    };
    enum SceneType {
        SINGLE_OBJECT,
        MULTIPLE_OBJECTS,
        CUSTOM_SCENE
    };

    static FieldType field_type;
    static SceneType scene_type;

    static SurfaceFunction field;
    static FastVertexCache cache;
    static bool useSmoothedNormals;
    static FastVertexCache* activeCachePtr;
    static float baseResolution;

    static void setActiveCache(FastVertexCache* cachePtr) {
        activeCachePtr = cachePtr;
    }

    static void restoreDefaultCache() {
        activeCachePtr = &cache;
    }

    static FastVertexCache& getActiveCache() {
        return activeCachePtr ? *activeCachePtr : cache;
    }

    static void clearCache() {
        cache.clear();
    }

    static void setField(FieldType);

    std::vector<Triangle> generateMesh(float minX, float maxX, float minY, float maxY, float minZ, float maxZ,
                                      int resolutionX, int resolutionY, int resolutionZ, float cubesize, 
                                      float isolevel = 0.0f);
 };

class LODParameters {
public:
    float cubeSize;
    int resolution;
    float effectiveDetail;
    void printStats(){
         std::cout << "  VoxelSize: " << effectiveDetail<< "  Voxels per cube: " << resolution << "^3 = "
                    << (resolution * resolution * resolution) << std::endl;
    }
    
};

class LODCalculator {
public:
	/*
	static LODParameters calculateLOD(const Vector3& objectCenter, const Vector3& objectSize, const Vector3& viewpoint) {
	    float distance = (objectCenter - viewpoint).length();
	    float cubeSize = 0.25f;
	    float referenceDistance = 5.0f;
	    
	    // Use baseResolution directly in the original formula
	    int resolution = (int)(MarchingCubes::baseResolution * referenceDistance / distance);
	    int new_resolution=resolution;
	    if (MarchingCubes::scene_type == MarchingCubes::CUSTOM_SCENE) {
			//std::cout<<" TERRAIN LOD"<<std::endl;
			new_resolution= 1;//std::max(1, std::min(2, resolution)); // Much lower cap for terrain
		} else {
			//std::cout<<" SINGLE OBJECT LOD"<<std::endl;
			new_resolution = std::max(2, std::min(32, resolution)); // Normal cap for other modes
		}
	    
	    //resolution = std::max(2, std::min(32, resolution));

#ifdef PRINT_STATS
	    std::cout << "Distance: " << distance << " Resolution base: " << MarchingCubes::baseResolution 
	                  << "  calc:" << resolution << " set:"<<new_resolution<<std::endl;
#endif	    
	    float voxelSize = cubeSize / new_resolution;

	    LODParameters lod;
	    lod.cubeSize = cubeSize;
	    lod.resolution = new_resolution;
	    lod.effectiveDetail = voxelSize;

	    return lod;
	}
	*/
	static LODParameters calculateLOD(const Vector3& objectCenter, const Vector3& objectSize, const Vector3& viewpoint) {
	    float distance = (objectCenter - viewpoint).length();
	    
	    LODParameters lod;
	    
	    if (MarchingCubes::scene_type == MarchingCubes::CUSTOM_SCENE) {
	        // TERRAIN MODE: Distance-based detail
	        lod.cubeSize = objectSize.x;  // One cube per patch (3.0)
	        
	        // Progressive LOD based on distance
	        if (distance < 5.0f) {
	            lod.resolution = 32;  // High detail nearby: 8³ = 512 voxels
	        } else if (distance < 10.0f) {
	            lod.resolution = 16;  // Medium detail
	        } else if (distance < 25.0f) {
	            lod.resolution = 4;  // Low detail
	        } else {
	            lod.resolution = 2;  // Minimal detail far away
	        }
	        
	        lod.effectiveDetail = lod.cubeSize / lod.resolution;
	    } else {
	        // NORMAL MODE: Original distance-based LOD
	        float cubeSize = 0.25f;
	        float referenceDistance = 5.0f;
	        int resolution = (int)(MarchingCubes::baseResolution * referenceDistance / distance);
	        resolution = std::max(2, std::min(32, resolution));
	        
	        lod.cubeSize = cubeSize;
	        lod.resolution = resolution;
	        lod.effectiveDetail = cubeSize / resolution;
	    }
	    
	    return lod;
	}
	static int snapToPowerOf2(int value) {
        if (value <= 2) return 2;
        if (value <= 4) return 4;
        if (value <= 8) return 8;
        if (value <= 16) return 16;
        return 16;  // Cap at 16
    }
};
class MarchingCubesObject {
private:
    Vector3 center;
    Vector3 size;
    std::string name;
    FastVertexCache cache;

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
    

    std::vector<Cube> subdivideVolume(const Vector3& boundsMin, const Vector3& boundsMax, float cubeSize) {
        std::vector<Cube> cubes;
        
        // Calculate center from bounds
        Vector3 center = (boundsMin + boundsMax) * 0.5f;
        Vector3 totalSize = boundsMax - boundsMin;
        
        // Use cube size to determine how many cubes per dimension
        int cubesPerDim = (int)round(totalSize.x / cubeSize); // Should be power of 2 from LOD calc
        
        // Recalculate actual cube size to fit exactly
        float actualCubeSize = totalSize.x / cubesPerDim; // Assume cubic
        
        Vector3 startPos = boundsMin;
        
        for (int x = 0; x < cubesPerDim; x++) {
            for (int y = 0; y < cubesPerDim; y++) {
                for (int z = 0; z < cubesPerDim; z++) {
                    Vector3 cubePos = startPos + Vector3(x * actualCubeSize, y * actualCubeSize, z * actualCubeSize);
                    cubes.push_back(Cube(cubePos, actualCubeSize));
                }
            }
        }
        
        return cubes;
    }
    
    std::vector<Cube> cullEmptyCubes(const std::vector<Cube>& cubes, float isolevel) {
        std::vector<Cube> activeCubes;
        stats.culledCubes = 0;
        stats.totalCubes = cubes.size();
        
        for (const Cube& cube : cubes) {
            if (cubeIntersectsSurface(cube, isolevel)) {
                activeCubes.push_back(cube);
            } else {
                stats.culledCubes++;
            }
        }
        return activeCubes;
    }
    
    bool cubeIntersectsSurface(const Cube& cube, float isolevel) {
        Vector3 corners[8] = {
            Vector3(cube.position.x, cube.position.y, cube.position.z),
            Vector3(cube.position.x + cube.size, cube.position.y, cube.position.z),
            Vector3(cube.position.x + cube.size, cube.position.y + cube.size, cube.position.z),
            Vector3(cube.position.x, cube.position.y + cube.size, cube.position.z),
            Vector3(cube.position.x, cube.position.y, cube.position.z + cube.size),
            Vector3(cube.position.x + cube.size, cube.position.y, cube.position.z + cube.size),
            Vector3(cube.position.x + cube.size, cube.position.y + cube.size, cube.position.z + cube.size),
            Vector3(cube.position.x, cube.position.y + cube.size, cube.position.z + cube.size)
        };
        
        float tolerance = cube.size * 0.5f;
        bool hasInside = false, hasOutside = false;
        
        for (int i = 0; i < 8; i++) {
            float value = cache.getValue(corners[i].x, corners[i].y, corners[i].z);
            if (value < isolevel + tolerance) hasInside = true;
            if (value >= isolevel - tolerance) hasOutside = true;
        }
        
        return hasInside && hasOutside;
    }

    std::vector<Triangle> generateMeshWithSpatialCulling(const Vector3& boundsMin, const Vector3& boundsMax,
                                                        float cubeSize, int resolution, float isolevel) {
        auto start = std::chrono::high_resolution_clock::now();
        
        std::vector<Cube> candidateCubes = subdivideVolume(boundsMin, boundsMax, cubeSize);
        
#ifdef CULL_CUBES
        std::vector<Cube> activeCubes = cullEmptyCubes(candidateCubes, isolevel);
#else
        std::vector<Cube> activeCubes=candidateCubes;
#endif
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        stats.treetime = duration.count();
        
        std::vector<Triangle> allTriangles;
        MarchingCubes mc;
        
        for (const Cube& cube : activeCubes) {
            std::vector<Triangle> cubeTriangles = mc.generateMesh(
                cube.position.x, cube.position.x + cube.size,
                cube.position.y, cube.position.y + cube.size,
                cube.position.z, cube.position.z + cube.size,
                resolution, resolution, resolution, cube.size, isolevel
            );
            allTriangles.insert(allTriangles.end(), cubeTriangles.begin(), cubeTriangles.end());
        }
        
        end = std::chrono::high_resolution_clock::now();
        duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
        stats.proctime = duration.count() - stats.treetime;
        
        return allTriangles;
    }

public:
    ObjectStats stats;
    LODParameters lod;

    MarchingCubesObject(Vector3 pos, Vector3 sz, std::string nm) 
        : center(pos), size(sz), name(nm) {}

    std::string getName() const { 
        return name; 
    }
    
    size_t getCacheSize() const { 
        return cache.getCacheSize(); 
    }

    std::vector<Triangle> generateMesh(const Vector3& viewpoint) {
        resetStats();
        auto startTime = std::chrono::high_resolution_clock::now();
        
        cache.scalarField = MarchingCubes::field;
        MarchingCubes::activeCachePtr = &cache;
        MarchingCubes::currentObjectCenter = center;

        lod = LODCalculator::calculateLOD(center, size, viewpoint);
                
        // Revert to original bounds calculation approach
        float noisePadding = std::max(0.5f, 0.8f + (8.0f - lod.resolution) * 0.1f);
        Vector3 paddedSize = size + Vector3(noisePadding, noisePadding, noisePadding);
        
        Vector3 boundsMin = center - paddedSize * 0.5f;
        Vector3 boundsMax = center + paddedSize * 0.5f;
        
        auto triangles = generateMeshWithSpatialCulling(boundsMin, boundsMax, lod.cubeSize, lod.resolution, 0.0f);

        if (MarchingCubes::useSmoothedNormals) {
            generateSmoothNormals(triangles);
        }
        
        auto endTime = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(endTime - startTime);
        stats.runtime = duration.count();
        stats.trianglesGenerated = triangles.size();
        stats.totalMemory = getCacheSize()*12;;
        
        return triangles;
    }

    void keepLargestComponent(std::vector<Triangle>& triangles) {
        if (triangles.empty()) return;

        std::unordered_map<uint64_t, std::vector<size_t>> vertexToTriangles;
        for (size_t i = 0; i < triangles.size(); i++) {
            for (int v = 0; v < 3; v++) {
                uint64_t key = cache.getVertexKey(triangles[i].vertices[v]);
                vertexToTriangles[key].push_back(i);
            }
        }

        std::vector<bool> visited(triangles.size(), false);
        std::vector<std::vector<size_t>> components;

        for (size_t i = 0; i < triangles.size(); i++) {
            if (!visited[i]) {
                std::vector<size_t> component;
                floodFillComponent(i, triangles, vertexToTriangles, visited, component);
                components.push_back(component);
            }
        }

        if (components.empty()) return;

        size_t largestIdx = 0;
        stats.removed=0;
        for (size_t i = 1; i < components.size(); i++) {
    	   stats.removed+=components[i].size();
           if (components[i].size() > components[largestIdx].size()) {
                largestIdx = i;
           }
        }
        stats.components = components.size();
        stats.floaters = components.size()-1;
        stats.largest = components[largestIdx].size();

        std::vector<Triangle> filteredTriangles;
        for (size_t triIdx : components[largestIdx]) {
            filteredTriangles.push_back(triangles[triIdx]);
        }

        triangles = std::move(filteredTriangles);
    }

    void floodFillComponent(size_t startTriangle, std::vector<Triangle>& triangles,
                           std::unordered_map<uint64_t, std::vector<size_t>>& vertexToTriangles,
                           std::vector<bool>& visited, std::vector<size_t>& component) {
        std::stack<size_t> stack;
        stack.push(startTriangle);
        visited[startTriangle] = true;

        while (!stack.empty()) {
            size_t current = stack.top();
            stack.pop();
            component.push_back(current);

            for (int v = 0; v < 3; v++) {
                uint64_t key = cache.getVertexKey(triangles[current].vertices[v]);
                auto it = vertexToTriangles.find(key);
                if (it != vertexToTriangles.end()) {
                    for (size_t neighborIdx : it->second) {
                        if (!visited[neighborIdx]) {
                            visited[neighborIdx] = true;
                            stack.push(neighborIdx);
                        }
                    }
                }
            }
        }
    }

    void generateSmoothNormals(std::vector<Triangle>& triangles) {
        if (triangles.empty()) return;
        
        std::unordered_map<uint64_t, Vector3> normalAccumulator;
        
        for (size_t triIdx = 0; triIdx < triangles.size(); triIdx++) {
            Triangle& tri = triangles[triIdx];
            
            Vector3 edge1 = tri.vertices[1] - tri.vertices[0];
            Vector3 edge2 = tri.vertices[2] - tri.vertices[0];
            Vector3 faceNormal = Vector3(
                edge1.y * edge2.z - edge1.z * edge2.y,
                edge1.z * edge2.x - edge1.x * edge2.z,
                edge1.x * edge2.y - edge1.y * edge2.x
            ).normalize();
            
            for (int vertIdx = 0; vertIdx < 3; vertIdx++) {
                uint64_t key = cache.getVertexKey(tri.vertices[vertIdx]);
                normalAccumulator[key] = normalAccumulator[key] + faceNormal;
            }
        }
        
        for (auto& pair : normalAccumulator) {
            Vector3& normal = pair.second;
            if (normal.length() > 0.001f) {
                normal = normal.normalize();
            } else {
                normal = Vector3(0, 1, 0);
            }
        }
        
        for (size_t triIdx = 0; triIdx < triangles.size(); triIdx++) {
            Triangle& tri = triangles[triIdx];
            Vector3 smoothNormal(0, 0, 0);
            
            for (int vertIdx = 0; vertIdx < 3; vertIdx++) {
                uint64_t key = cache.getVertexKey(tri.vertices[vertIdx]);
                smoothNormal = smoothNormal + normalAccumulator[key];
            }
            
            tri.normal = smoothNormal.normalize();
        }
    }

    void saveOBJWithNormals(std::vector<Triangle>& triangles, const std::string& filename) {
        FILE* file = fopen(filename.c_str(), "w");
        
        if (!file) {
            std::cout << "ERROR: Could not open file: " << filename << std::endl;
            return;
        }
        
        fprintf(file, "# OBJ file with smooth normals\n");
        fprintf(file, "# Generated by Marching Cubes Object\n");
        fprintf(file, "# Triangles: %zu\n", triangles.size());
        
        std::unordered_map<uint64_t, int> vertexIndexMap;
        std::vector<Vector3> uniqueVertices;
        std::vector<Vector3> uniqueNormals;
        
        for (size_t t = 0; t < triangles.size(); t++) {
            Triangle& tri = triangles[t];
            for (int v = 0; v < 3; v++) {
                uint64_t key = cache.getVertexKey(tri.vertices[v]);
                if (vertexIndexMap.find(key) == vertexIndexMap.end()) {
                    vertexIndexMap[key] = uniqueVertices.size();
                    uniqueVertices.push_back(tri.vertices[v]);
                    uniqueNormals.push_back(tri.normal);
                }
            }
        }
        
        for (size_t i = 0; i < uniqueVertices.size(); i++) {
            const Vector3& v = uniqueVertices[i];
            fprintf(file, "v %f %f %f\n", v.x, v.y, v.z);
        }
        
        for (size_t i = 0; i < uniqueNormals.size(); i++) {
            const Vector3& n = uniqueNormals[i];
            fprintf(file, "vn %f %f %f\n", n.x, n.y, n.z);
        }
        
        for (size_t t = 0; t < triangles.size(); t++) {
            Triangle& tri = triangles[t];
            int idx[3];
            for (int v = 0; v < 3; v++) {
                uint64_t key = cache.getVertexKey(tri.vertices[v]);
                idx[v] = vertexIndexMap[key] + 1;
            }
            
            fprintf(file, "f %d//%d %d//%d %d//%d\n", 
                    idx[0], idx[0], idx[1], idx[1], idx[2], idx[2]);
        }
        
        fclose(file);
        
        std::cout << "Saved OBJ with smooth normals: " << uniqueVertices.size() 
                  << " vertices, " << triangles.size() << " faces to " << filename << std::endl;
    }

    void printStats() {
        std::cout << "=== Object '" << name << "' Stats ===" << std::endl;
        lod.printStats();
        cache.printStats();
        
        if (stats.totalCubes > 0) {
            std::cout << "  Cubes:     active " << (stats.totalCubes - stats.culledCubes)
                      << " culled:" << stats.culledCubes 
                      << "/" << stats.totalCubes
                      << " (" << 100.0 * stats.culledCubes / stats.totalCubes << " %)" << std::endl;
        }
        if (stats.floaters > 0) {
            std::cout << "  Floaters:  " << stats.floaters << " Triangles kept: "<<stats.largest<<" removed: "<<stats.removed<<std::endl;
        }        
        std::cout << "  Triangles: " << stats.trianglesGenerated << std::endl;
        std::cout << "  Tm Cubes:  " << stats.treetime / 1e3 << " ms" << std::endl;
        std::cout << "  Tm Voxels: " << stats.proctime / 1e6 << " s" << std::endl;
        std::cout << "  Tm Total:  " << stats.runtime / 1e6 << " s" << std::endl;
    }

    void resetStats() { 
        stats = {}; 
    }

    void clearCache() {
        cache.clear();
    }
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
	std::vector<MarchingCubesObject*> objects;
	std::map<std::string, MarchingCubesObject*> objectMap; // Name -> object lookup
    Vector3 viewpoint;
    std::vector<Vector3> markers;
    
    std::map<std::pair<int,int>, PatchInfo> activePatches; // Grid coordinates -> patch info
    Vector3 lastViewpoint;
    float viewpointChangeThreshold = 2.0f; // Regenerate if camera moves this far
    void addNewPatches(const std::set<std::pair<int,int>>& desiredPatches);

    
    void addMarkerGeometry(FILE* file, const Vector3& position, float size, const std::string& label) {
        fprintf(file, "# %s marker at %f %f %f\n", label.c_str(), position.x, position.y, position.z);
        
        // 8 vertices for cube marker
        fprintf(file, "v %f %f %f\n", position.x - size, position.y - size, position.z - size);
        fprintf(file, "v %f %f %f\n", position.x + size, position.y - size, position.z - size);
        fprintf(file, "v %f %f %f\n", position.x + size, position.y + size, position.z - size);
        fprintf(file, "v %f %f %f\n", position.x - size, position.y + size, position.z - size);
        fprintf(file, "v %f %f %f\n", position.x - size, position.y - size, position.z + size);
        fprintf(file, "v %f %f %f\n", position.x + size, position.y - size, position.z + size);
        fprintf(file, "v %f %f %f\n", position.x + size, position.y + size, position.z + size);
        fprintf(file, "v %f %f %f\n", position.x - size, position.y + size, position.z + size);
    }
    
    void addMarkerFaces(FILE* file, int startVertex, int markerCount) {
        fprintf(file, "# Marker faces\n");
        
        for (int m = 0; m < markerCount; m++) {
            int base = startVertex + (m * 8);
            
            // 12 triangular faces for each cube marker
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+1, base+2, base+3, base+1, base+3, base+4);
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+5, base+7, base+6, base+5, base+8, base+7);
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+1, base+5, base+6, base+1, base+6, base+2);
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+3, base+7, base+8, base+3, base+8, base+4);
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+1, base+4, base+8, base+1, base+8, base+5);
            fprintf(file, "f %d %d %d\nf %d %d %d\n", base+2, base+6, base+7, base+2, base+7, base+3);
        }
    }
    
public:
    ~MarchingCubesScene() {
        for (auto obj : objects) {
            delete obj;
        }
        objects.clear();
    }
    
    void setViewpoint(Vector3 vp) { 
        viewpoint = vp; 
    }
    
    Vector3 getViewpoint() const { 
        return viewpoint; 
    }
    
    void addObject(Vector3 center, Vector3 size, std::string name) {
        // Check if object already exists
        if (objectMap.find(name) == objectMap.end()) {
            MarchingCubesObject* obj = new MarchingCubesObject(center, size, name);
            objects.push_back(obj);
            objectMap[name] = obj;  // CRITICAL: Add to map for tracking
        }
    }
    
    void addMarker(Vector3 position, std::string label = "") {
        markers.push_back(position);
        std::cout << "Added marker '" << label << "' at (" << position.x << "," << position.y << "," << position.z << ")" << std::endl;
    }
    
    std::vector<Triangle> generateScene(bool clearCachesAfterEach = true) {
        std::vector<Triangle> allTriangles;
        
        for (auto obj : objects) {
            auto objTriangles = obj->generateMesh(viewpoint);
#ifdef CULL_FLOATERS
            obj->keepLargestComponent(objTriangles);
#endif
#ifdef PRINT_STATS
            obj->printStats();
#endif            
            allTriangles.insert(allTriangles.end(), objTriangles.begin(), objTriangles.end());
            
            if (clearCachesAfterEach) {
                obj->clearCache();
            }
        }
        
        return allTriangles;
    }
    
    void saveScene(const std::string& filename, bool includeMarkers = true) {
        // Generate all triangles
        auto allTriangles = generateScene(true);
        
        FILE* file = fopen(filename.c_str(), "w");
        if (!file) {
            std::cout << "ERROR: Could not open file: " << filename << std::endl;
            return;
        }
        
        // Write header
        fprintf(file, "# Multi-object scene generated by Marching Cubes\n");
        fprintf(file, "# Total triangles: %zu\n", allTriangles.size());
        fprintf(file, "# Viewpoint: %f %f %f\n", viewpoint.x, viewpoint.y, viewpoint.z);
        
        // Write all triangle vertices
        fprintf(file, "# Mesh vertices\n");
        for (size_t t = 0; t < allTriangles.size(); t++) {
            Triangle& tri = allTriangles[t];
            for (int v = 0; v < 3; v++) {
                fprintf(file, "v %f %f %f\n", tri.vertices[v].x, tri.vertices[v].y, tri.vertices[v].z);
            }
        }
        
        int meshVertexCount = allTriangles.size() * 3;
        
        // Add marker vertices
        if (includeMarkers) {
            fprintf(file, "# Viewpoint marker vertices\n");
            Vector3 vp = viewpoint;
            float size = 0.2f;
            
            // 8 vertices for viewpoint marker cube
            fprintf(file, "v %f %f %f\n", vp.x - size, vp.y - size, vp.z - size);
            fprintf(file, "v %f %f %f\n", vp.x + size, vp.y - size, vp.z - size);
            fprintf(file, "v %f %f %f\n", vp.x + size, vp.y + size, vp.z - size);
            fprintf(file, "v %f %f %f\n", vp.x - size, vp.y + size, vp.z - size);
            fprintf(file, "v %f %f %f\n", vp.x - size, vp.y - size, vp.z + size);
            fprintf(file, "v %f %f %f\n", vp.x + size, vp.y - size, vp.z + size);
            fprintf(file, "v %f %f %f\n", vp.x + size, vp.y + size, vp.z + size);
            fprintf(file, "v %f %f %f\n", vp.x - size, vp.y + size, vp.z + size);
        }
        
        // Write normals if smooth normals are enabled
        if (MarchingCubes::useSmoothedNormals) {
            fprintf(file, "# Normals\n");
            for (size_t t = 0; t < allTriangles.size(); t++) {
                Triangle& tri = allTriangles[t];
                // Write the same normal for all 3 vertices of each triangle
                for (int v = 0; v < 3; v++) {
                    fprintf(file, "vn %f %f %f\n", tri.normal.x, tri.normal.y, tri.normal.z);
                }
            }
        }
        
        // Write main mesh faces
        fprintf(file, "# Main mesh faces (%zu triangles)\n", allTriangles.size());
        for (size_t t = 0; t < allTriangles.size(); t++) {
            int base = t * 3 + 1; // +1 for OBJ 1-based indexing
            
            if (MarchingCubes::useSmoothedNormals) {
                fprintf(file, "f %d//%d %d//%d %d//%d\n", base, base, base+1, base+1, base+2, base+2);
            } else {
                fprintf(file, "f %d %d %d\n", base, base+1, base+2);
            }
        }
        
        // Write marker faces
        if (includeMarkers) {
            fprintf(file, "# Viewpoint marker faces\n");
            int base = meshVertexCount + 1;
            
            // 12 triangular faces for cube
            fprintf(file, "f %d %d %d\n", base+0, base+1, base+2);
            fprintf(file, "f %d %d %d\n", base+0, base+2, base+3);
            fprintf(file, "f %d %d %d\n", base+4, base+6, base+5);
            fprintf(file, "f %d %d %d\n", base+4, base+7, base+6);
            fprintf(file, "f %d %d %d\n", base+0, base+4, base+5);
            fprintf(file, "f %d %d %d\n", base+0, base+5, base+1);
            fprintf(file, "f %d %d %d\n", base+2, base+6, base+7);
            fprintf(file, "f %d %d %d\n", base+2, base+7, base+3);
            fprintf(file, "f %d %d %d\n", base+0, base+3, base+7);
            fprintf(file, "f %d %d %d\n", base+0, base+7, base+4);
            fprintf(file, "f %d %d %d\n", base+1, base+5, base+6);
            fprintf(file, "f %d %d %d\n", base+1, base+6, base+2);
        }
        
        fclose(file);
        
        std::cout << "Saved scene with "<<objects.size()<<" Objects " << allTriangles.size() << " triangles";
        if (includeMarkers) {
            std::cout << " with marker";
        }
        if (MarchingCubes::useSmoothedNormals) {
            std::cout << " with smooth normals";
        }
        std::cout << " to " << filename << std::endl;
    }
    ScenePerformanceStats getPerformanceStats() {
        ScenePerformanceStats sceneStats;
        
        for (auto obj : objects) {
            // Access the public ObjectStats
            sceneStats.totalBuildTime += obj->stats.runtime / 1e6; // Convert microseconds to seconds
            sceneStats.totalMemoryMB += obj->stats.totalMemory;
            sceneStats.totalTriangles += obj->stats.trianglesGenerated;
        }
        sceneStats.totalObjects = objects.size();
        
        return sceneStats;
    }
	void removeObject(const std::string &name) {
		auto it = objectMap.find(name);
		if (it != objectMap.end()) {
			// Remove from objects vector
			objects.erase(
					std::remove(objects.begin(), objects.end(), it->second),
					objects.end());
			delete it->second;
			objectMap.erase(it);
		}
	}
	bool hasObject(const std::string &name) const {
		return objectMap.find(name) != objectMap.end();
	}
	// Get all object names
	std::vector<std::string> getObjectNames() const {
		std::vector<std::string> names;
		for (const auto& pair : objectMap) {
			names.push_back(pair.first);
		}
		return names;
	}
};

#endif
