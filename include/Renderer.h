#pragma once

#include <string>
#include "PhysicsEngine.h"

struct Camera {
    Vec3  position;
    Vec3  target;
    Vec3  up;
    float fov;
    float aspect;
    float nearPlane;
    float farPlane;

    Camera();
    void updateMatrices(float view[16], float proj[16]) const;
    void orbit(float deltaX, float deltaY);
    void zoom(float delta);
    Vec3 screenToWorld(float screenX, float screenY, int winWidth, int winHeight) const;
};

class Renderer {
public:
    Renderer();
    ~Renderer();

    bool init(int width, int height, const std::string& shaderDir);
    void shutdown();

    void setViewport(int width, int height);
    void clear(float r, float g, float b, float a = 1.0f);

    void updateBuffers(const PhysicsEngine& engine);
    void render(const PhysicsEngine& engine, bool drawWireframe = true, bool drawFaces = true);

    Camera& getCamera();
    const Camera& getCamera() const;

    Vec3 unproject(float screenX, float screenY, int winWidth, int winHeight) const;

private:
    bool loadShader(const std::string& vsPath, const std::string& fsPath, unsigned int& program);
    std::string readFile(const std::string& path);

    unsigned int m_shaderProgram;
    unsigned int m_vao;
    unsigned int m_vboPositions;
    unsigned int m_vboNormals;
    unsigned int m_eboIndices;
    unsigned int m_eboWireframe;

    int  m_vertexCount;
    int  m_faceIndexCount;
    int  m_wireIndexCount;

    int  m_viewportWidth;
    int  m_viewportHeight;

    Camera m_camera;
    bool   m_initialized;
};
