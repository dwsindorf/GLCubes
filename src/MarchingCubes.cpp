#include "MarchingCubes.h"
#include <fstream>
#include <cmath>

float sphere(float x, float y, float z) {
    float radius = 1.0f;
    
    // Use object-relative coordinates
    float objX = x - MarchingCubes::currentObjectCenter.x;
    float objY = y - MarchingCubes::currentObjectCenter.y;
    float objZ = z - MarchingCubes::currentObjectCenter.z;
    
    float distance = sqrt(objX*objX + objY*objY + objZ*objZ);
    return radius - distance;
}

float cube(float x, float y, float z) {
    float size = 1.0f;
    
    // Use object-relative coordinates
    float objX = x - MarchingCubes::currentObjectCenter.x;
    float objY = y - MarchingCubes::currentObjectCenter.y;
    float objZ = z - MarchingCubes::currentObjectCenter.z;
    
    if (std::abs(objX) < size && std::abs(objY) < size && std::abs(objZ) < size) {
        return 1.0f;
    } else {
        return -1.0f;
    }
}

float noisySphere(float x, float y, float z) {
    int objectSeed = (int)(MarchingCubes::currentObjectCenter.x * 1000 + 
                          MarchingCubes::currentObjectCenter.y * 1000 + 
                          MarchingCubes::currentObjectCenter.z * 1000) + 42;

    static std::unordered_map<int, PerlinNoise> noiseGenerators;
    if (noiseGenerators.find(objectSeed) == noiseGenerators.end()) {
        noiseGenerators[objectSeed] = PerlinNoise(objectSeed);
    }
    
    PerlinNoise& noise = noiseGenerators[objectSeed];
    float objX = x - MarchingCubes::currentObjectCenter.x;
    float objY = y - MarchingCubes::currentObjectCenter.y;
    float objZ = z - MarchingCubes::currentObjectCenter.z;
    
    int orders = 4;
    float fstart = 1;
    float fdelta = 2.0;
    float adelta = 0.5;
    float f = fstart;
    float a = 0.5;
    
    float radius = 1.0f;
    float baseDistance = sqrt(objX*objX + objY*objY + objZ*objZ);
    float baseSphere = radius - baseDistance;
    
    float noiseValue = 0;
    for(int i = 0; i < orders; i++) {
        noiseValue += noise.noise(x * f, y * f, z * f) * a;
        a *= adelta;
        f *= fdelta;
    }
    return baseSphere + noiseValue;
}

float terrain(float x, float y, float z) {
    // Generate consistent terrain height regardless of patch
    static PerlinNoise terrainNoise(12345);
    
    // Multi-octave terrain generation
    float height = 0;
    float scale = 0.2f;  // Terrain frequency
    float amplitude = 3.0f;
    
    height += terrainNoise.octaveNoise(x * scale, 0, z * scale, 6, 0.7f) * amplitude;
    
    // Return signed distance: positive above surface, negative below
    return height - y;
}

//#define TEST
float terrain3D(float x, float y, float z) {
#ifdef TEST
	return (1.0f - y) * 0.5f;
#else
    static PerlinNoise noise1(12345);
    static PerlinNoise noise2(67890);
    
    // Reduced complexity - fewer octaves and layers
    float scale1 = 0.3f;
    float scale2 = 0.8f;
     
    // Simpler terrain with fewer octaves
    float terrain = noise1.octaveNoise(x * scale1, y * scale1 * 0.2f, z * scale1, 2, 0.5f) * 2.0f; // Reduced from 4 octaves to 2
    float caves = noise2.octaveNoise(x * scale2, y * scale2, z * scale2, 4, 0.3f) * 1.0f; // Reduced from 3 octaves to 1
    
    float density = 0.5*terrain + caves;
    density += (1.0f - y) * 0.5f;
    
    return density;
#endif
}
// Static variable definitions
SurfaceFunction MarchingCubes::field = &noisySphere;
FastVertexCache MarchingCubes::cache;
FastVertexCache* MarchingCubes::activeCachePtr = &MarchingCubes::cache;
MarchingCubes::FieldType MarchingCubes::field_type = TERRAIN;
MarchingCubes::SceneType MarchingCubes::scene_type = CUSTOM_SCENE;
Vector3 MarchingCubes::currentObjectCenter;
bool MarchingCubes::useSmoothedNormals = false;
float MarchingCubes::baseResolution=8.0f;
float MarchingCubes::isoLevel = 0.0f;

std::map<int, int> LODCalculator::s_lodStats;
float LODCalculator::s_terrainDetailScale=1.0f;
float LODCalculator::s_fovHorizontal = 70.0f * M_PI / 180.0f;
float LODCalculator::s_nearDist = 3.0f;
float LODCalculator::s_farDist = 80.0f;

void MarchingCubes::setField(FieldType newtype) {
    switch(newtype) {
    case MarchingCubes::SPHERE:
        field = sphere;
        break;
    case MarchingCubes::CUBE:
        field = cube;
        break;
    case MarchingCubes::TERRAIN:
        field = terrain3D;
        break;
    default:
    case MarchingCubes::NOISE:
        field = noisySphere;
        break;
    }
}
Vector3 MarchingCubes::interpolateVertex(const Vector3& p1, const Vector3& p2, float val1, float val2, float isolevel) {
    if (std::abs(isolevel - val1) < 0.00001f) return p1;
    if (std::abs(isolevel - val2) < 0.00001f) return p2;
    if (std::abs(val1 - val2) < 0.00001f) return p1;
    
    float mu = (isolevel - val1) / (val2 - val1);
    return Vector3(
        p1.x + mu * (p2.x - p1.x),
        p1.y + mu * (p2.y - p1.y),
        p1.z + mu * (p2.z - p1.z)
    );
}

void MarchingCubes::addTriangle(const Vector3& v1, const Vector3& v2, const Vector3& v3, std::vector<Triangle>& triangles) {
    Triangle tri;
    tri.vertices[0] = v1;
    tri.vertices[1] = v2;
    tri.vertices[2] = v3;
    
    // Calculate normal
    Vector3 edge1 = v2 - v1;
    Vector3 edge2 = v3 - v1;
    tri.normal = Vector3(
        edge1.y * edge2.z - edge1.z * edge2.y,
        edge1.z * edge2.x - edge1.x * edge2.z,
        edge1.x * edge2.y - edge1.y * edge2.x
    ).normalize();
    
    triangles.push_back(tri);
}

void MarchingCubes::generateTrianglesForCube(int cubeIndex, const Vector3 vertList[12], std::vector<Triangle>& triangles) {
    for (int i = 0; triTable[cubeIndex][i] != -1; i += 3) {
        if (i + 2 < 16 && triTable[cubeIndex][i+1] != -1 && triTable[cubeIndex][i+2] != -1) {
            addTriangle(vertList[triTable[cubeIndex][i]], 
                       vertList[triTable[cubeIndex][i+1]], 
                       vertList[triTable[cubeIndex][i+2]], 
                       triangles);
        }
    }
}

std::vector<Triangle> MarchingCubes::generateMesh(
    float minX, float maxX, float minY, float maxY, float minZ, float maxZ,
    int resolutionX, int resolutionY, int resolutionZ, float cubesize,
    float isolevel) {

    std::vector<Triangle> triangles;
    
    float stepX = (maxX - minX) / resolutionX;
    float stepY = (maxY - minY) / resolutionY;
    float stepZ = (maxZ - minZ) / resolutionZ;
    
    // Edge vertex mappings (cube edges to vertices)
    int edgeVertices[12][2] = {
        {0,1}, {1,2}, {2,3}, {3,0}, // Bottom face edges
        {4,5}, {5,6}, {6,7}, {7,4}, // Top face edges  
        {0,4}, {1,5}, {2,6}, {3,7}  // Vertical edges
    };
 
    SurfaceFunction surface;

    surface = [](float x, float y, float z) -> float {
        return MarchingCubes::getActiveCache().getValue(x, y, z);
    };
     
    for (int x = 0; x < resolutionX; x++) {
        for (int y = 0; y < resolutionY; y++) {
            for (int z = 0; z < resolutionZ; z++) {
                Vector3 cubeVertices[8];
                float cubeValues[8];
                
                // Define cube vertices
                float px = minX + x * stepX;
                float py = minY + y * stepY;
                float pz = minZ + z * stepZ;
                
                cubeVertices[0] = Vector3(px, py, pz);
                cubeVertices[1] = Vector3(px + stepX, py, pz);
                cubeVertices[2] = Vector3(px + stepX, py + stepY, pz);
                cubeVertices[3] = Vector3(px, py + stepY, pz);
                cubeVertices[4] = Vector3(px, py, pz + stepZ);
                cubeVertices[5] = Vector3(px + stepX, py, pz + stepZ);
                cubeVertices[6] = Vector3(px + stepX, py + stepY, pz + stepZ);
                cubeVertices[7] = Vector3(px, py + stepY, pz + stepZ);
 
                
                // Sample scalar field at cube vertices
                for (int i = 0; i < 8; i++) {
                    cubeValues[i] = surface(cubeVertices[i].x, cubeVertices[i].y, cubeVertices[i].z);
                }
                
                // Determine cube configuration
                int cubeIndex = 0;
                for (int i = 0; i < 8; i++) {
                    if (cubeValues[i] < isolevel) {
                        cubeIndex |= (1 << i);
                    }
                }
                
                // Skip if voxel is entirely inside or outside
#ifdef CULL_CUBES
                if (edgeTable[cubeIndex] == 0) {
                    continue;
                }
#endif
              
                // Find intersection points on edges
                Vector3 vertList[12];
                for (int i = 0; i < 12; i++) {
                    if (edgeTable[cubeIndex] & (1 << i)) {
                        int v1 = edgeVertices[i][0];
                        int v2 = edgeVertices[i][1];
                        vertList[i] = interpolateVertex(
                            cubeVertices[v1], cubeVertices[v2], 
                            cubeValues[v1], cubeValues[v2], isolevel
                        );
                    }
                }
                
                // Generate triangles for this cube
                generateTrianglesForCube(cubeIndex, vertList, triangles);
            }
        }
    }
    
    return triangles;
}

