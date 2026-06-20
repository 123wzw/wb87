#include "Renderer.h"
#include <glad/gl.h>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <array>

static void mat4Identity(float m[16]) {
    for (int i = 0; i < 16; ++i) m[i] = 0.0f;
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

static void mat4Multiply(const float a[16], const float b[16], float out[16]) {
    float r[16];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r[i * 4 + j] =
                a[i * 4 + 0] * b[0 * 4 + j] +
                a[i * 4 + 1] * b[1 * 4 + j] +
                a[i * 4 + 2] * b[2 * 4 + j] +
                a[i * 4 + 3] * b[3 * 4 + j];
        }
    }
    for (int i = 0; i < 16; ++i) out[i] = r[i];
}

static void mat4Perspective(float fovY, float aspect, float nearP, float farP, float out[16]) {
    float f = 1.0f / std::tan(fovY * 0.5f);
    for (int i = 0; i < 16; ++i) out[i] = 0.0f;
    out[0] = f / aspect;
    out[5] = f;
    out[10] = (farP + nearP) / (nearP - farP);
    out[11] = -1.0f;
    out[14] = (2.0f * farP * nearP) / (nearP - farP);
}

static void mat4LookAt(const Vec3& eye, const Vec3& center, const Vec3& up, float out[16]) {
    Vec3 f = (center - eye).normalized();
    Vec3 s = f.cross(up).normalized();
    Vec3 u = s.cross(f);

    out[0] = s.x;  out[1] = u.x;  out[2] = -f.x; out[3] = 0.0f;
    out[4] = s.y;  out[5] = u.y;  out[6] = -f.y; out[7] = 0.0f;
    out[8] = s.z;  out[9] = u.z;  out[10] = -f.z; out[11] = 0.0f;
    out[12] = -s.dot(eye);
    out[13] = -u.dot(eye);
    out[14] = f.dot(eye);
    out[15] = 1.0f;
}

static bool mat4Invert(const float m[16], float out[16]) {
    float inv[16];
    inv[0] =  m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15]
            + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    inv[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15]
            - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    inv[8] =  m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15]
            + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    inv[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14]
             - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    inv[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15]
            - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    inv[5] =  m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15]
            + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    inv[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15]
            - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    inv[13] =  m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14]
             + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    inv[2] =  m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15]
            + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    inv[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15]
            - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    inv[10] =  m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15]
             + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    inv[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14]
             - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    inv[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11]
            - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    inv[7] =  m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11]
            + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    inv[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11]
             - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    inv[15] =  m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10]
             + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];

    float det = m[0] * inv[0] + m[1] * inv[4] + m[2] * inv[8] + m[3] * inv[12];
    if (std::abs(det) < 1e-10f) return false;
    for (int i = 0; i < 16; ++i) out[i] = inv[i] / det;
    return true;
}

static void vec3Transform(const float m[16], const Vec3& v, float w, Vec3& out) {
    out.x = m[0] * v.x + m[4] * v.y + m[8] * v.z + m[12] * w;
    out.y = m[1] * v.x + m[5] * v.y + m[9] * v.z + m[13] * w;
    out.z = m[2] * v.x + m[6] * v.y + m[10] * v.z + m[14] * w;
    float ow = m[3] * v.x + m[7] * v.y + m[11] * v.z + m[15] * w;
    if (std::abs(ow) > 1e-8f) {
        out.x /= ow; out.y /= ow; out.z /= ow;
    }
}

Camera::Camera()
    : position(0.0f, 2.0f, 15.0f),
      target(0.0f, 0.0f, 0.0f),
      up(0.0f, 1.0f, 0.0f),
      fov(45.0f * 3.14159265f / 180.0f),
      aspect(16.0f / 9.0f),
      nearPlane(0.1f),
      farPlane(100.0f) {}

void Camera::updateMatrices(float view[16], float proj[16]) const {
    mat4LookAt(position, target, up, view);
    mat4Perspective(fov, aspect, nearPlane, farPlane, proj);
}

void Camera::orbit(float deltaX, float deltaY) {
    Vec3 toPos = position - target;
    float r = toPos.length();
    float theta = std::atan2(toPos.x, toPos.z);
    float phi = std::acos(std::max(-1.0f, std::min(1.0f, toPos.y / r)));

    theta -= deltaX * 0.005f;
    phi = std::max(0.01f, std::min(3.13f, phi - deltaY * 0.005f));

    float sinPhi = std::sin(phi);
    position.x = target.x + r * sinPhi * std::sin(theta);
    position.y = target.y + r * std::cos(phi);
    position.z = target.z + r * sinPhi * std::cos(theta);
}

void Camera::zoom(float delta) {
    Vec3 dir = (position - target).normalized();
    float dist = (position - target).length();
    dist = std::max(2.0f, std::min(50.0f, dist * (1.0f + delta * 0.001f)));
    position = target + dir * dist;
}

Vec3 Camera::screenToWorld(float screenX, float screenY, int winWidth, int winHeight) const {
    float view[16], proj[16];
    updateMatrices(view, proj);

    float vp[16];
    mat4Multiply(proj, view, vp);
    float invVp[16];
    if (!mat4Invert(vp, invVp)) return target;

    float nx = (2.0f * screenX) / static_cast<float>(winWidth) - 1.0f;
    float ny = 1.0f - (2.0f * screenY) / static_cast<float>(winHeight);

    Vec3 nearP;
    vec3Transform(invVp, Vec3(nx, ny, -1.0f), 1.0f, nearP);

    Vec3 farP;
    vec3Transform(invVp, Vec3(nx, ny, 1.0f), 1.0f, farP);

    Vec3 rayDir = (farP - nearP).normalized();
    float t = -position.y / rayDir.y;
    if (t > 0.0f && t < 50.0f) {
        return position + rayDir * t;
    }
    return position + rayDir * 5.0f;
}

Renderer::Renderer()
    : m_shaderProgram(0), m_vao(0), m_vboPositions(0),
      m_vboNormals(0), m_eboIndices(0), m_eboWireframe(0),
      m_vertexCount(0), m_faceIndexCount(0), m_wireIndexCount(0),
      m_viewportWidth(1280), m_viewportHeight(720),
      m_initialized(false) {}

Renderer::~Renderer() {
    if (m_initialized) shutdown();
}

std::string Renderer::readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << path << std::endl;
        return "";
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

bool Renderer::loadShader(const std::string& vsPath, const std::string& fsPath, unsigned int& program) {
    std::string vsSrc = readFile(vsPath);
    std::string fsSrc = readFile(fsPath);
    if (vsSrc.empty() || fsSrc.empty()) return false;

    const char* vsCStr = vsSrc.c_str();
    const char* fsCStr = fsSrc.c_str();

    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vsCStr, nullptr);
    glCompileShader(vs);

    int success;
    char infoLog[512];
    glGetShaderiv(vs, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vs, 512, nullptr, infoLog);
        std::cerr << "Vertex shader compile error:\n" << infoLog << std::endl;
        glDeleteShader(vs);
        return false;
    }

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fsCStr, nullptr);
    glCompileShader(fs);

    glGetShaderiv(fs, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fs, 512, nullptr, infoLog);
        std::cerr << "Fragment shader compile error:\n" << infoLog << std::endl;
        glDeleteShader(vs);
        glDeleteShader(fs);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Shader link error:\n" << infoLog << std::endl;
        glDeleteShader(vs);
        glDeleteShader(fs);
        glDeleteProgram(program);
        return false;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return true;
}

bool Renderer::init(int width, int height, const std::string& shaderDir) {
    m_viewportWidth = width;
    m_viewportHeight = height;
    m_camera.aspect = static_cast<float>(width) / static_cast<float>(height);

    std::string vsPath = shaderDir + "/cloth.vert";
    std::string fsPath = shaderDir + "/cloth.frag";
    if (!loadShader(vsPath, fsPath, m_shaderProgram)) return false;

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vboPositions);
    glGenBuffers(1, &m_vboNormals);
    glGenBuffers(1, &m_eboIndices);
    glGenBuffers(1, &m_eboWireframe);

    m_initialized = true;
    return true;
}

void Renderer::shutdown() {
    if (!m_initialized) return;
    glDeleteBuffers(1, &m_vboPositions);
    glDeleteBuffers(1, &m_vboNormals);
    glDeleteBuffers(1, &m_eboIndices);
    glDeleteBuffers(1, &m_eboWireframe);
    glDeleteVertexArrays(1, &m_vao);
    glDeleteProgram(m_shaderProgram);
    m_initialized = false;
}

void Renderer::setViewport(int width, int height) {
    m_viewportWidth = width;
    m_viewportHeight = height;
    m_camera.aspect = static_cast<float>(width) / static_cast<float>(height);
    glViewport(0, 0, width, height);
}

void Renderer::clear(float r, float g, float b, float a) {
    glClearColor(r, g, b, a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
}

void Renderer::updateBuffers(const PhysicsEngine& engine) {
    const auto& particles = engine.getParticles();
    int gw = engine.getGridWidth();
    int gh = engine.getGridHeight();
    m_vertexCount = static_cast<int>(particles.size());

    std::vector<float> positions(m_vertexCount * 3);
    std::vector<float> normals(m_vertexCount * 3, 0.0f);

    for (int i = 0; i < m_vertexCount; ++i) {
        positions[i * 3 + 0] = particles[i].position.x;
        positions[i * 3 + 1] = particles[i].position.y;
        positions[i * 3 + 2] = particles[i].position.z;
    }

    auto idx = [gw](int i, int j) { return j * gw + i; };

    for (int j = 0; j < gh - 1; ++j) {
        for (int i = 0; i < gw - 1; ++i) {
            int a = idx(i, j);
            int b = idx(i + 1, j);
            int c = idx(i, j + 1);
            int d = idx(i + 1, j + 1);

            Vec3 v0(particles[a].position.x, particles[a].position.y, particles[a].position.z);
            Vec3 v1(particles[b].position.x, particles[b].position.y, particles[b].position.z);
            Vec3 v2(particles[c].position.x, particles[c].position.y, particles[c].position.z);
            Vec3 v3(particles[d].position.x, particles[d].position.y, particles[d].position.z);

            Vec3 n1 = (v1 - v0).cross(v2 - v0).normalized();
            Vec3 n2 = (v3 - v1).cross(v2 - v1).normalized();

            auto addNormal = [&](int vi, const Vec3& n) {
                normals[vi * 3 + 0] += n.x;
                normals[vi * 3 + 1] += n.y;
                normals[vi * 3 + 2] += n.z;
            };
            addNormal(a, n1); addNormal(b, n1); addNormal(c, n1);
            addNormal(b, n2); addNormal(d, n2); addNormal(c, n2);
        }
    }
    for (int i = 0; i < m_vertexCount; ++i) {
        Vec3 n(normals[i * 3], normals[i * 3 + 1], normals[i * 3 + 2]);
        n = n.normalized();
        normals[i * 3 + 0] = n.x;
        normals[i * 3 + 1] = n.y;
        normals[i * 3 + 2] = n.z;
    }

    std::vector<unsigned int> faceIndices;
    faceIndices.reserve((gh - 1) * (gw - 1) * 6);
    for (int j = 0; j < gh - 1; ++j) {
        for (int i = 0; i < gw - 1; ++i) {
            faceIndices.push_back(idx(i, j));
            faceIndices.push_back(idx(i + 1, j));
            faceIndices.push_back(idx(i, j + 1));
            faceIndices.push_back(idx(i + 1, j));
            faceIndices.push_back(idx(i + 1, j + 1));
            faceIndices.push_back(idx(i, j + 1));
        }
    }
    m_faceIndexCount = static_cast<int>(faceIndices.size());

    const auto& springs = engine.getSprings();
    std::vector<unsigned int> wireIndices;
    wireIndices.reserve(springs.size() * 2);
    for (const auto& s : springs) {
        if (s.active) {
            wireIndices.push_back(static_cast<unsigned int>(s.indexA));
            wireIndices.push_back(static_cast<unsigned int>(s.indexB));
        }
    }
    m_wireIndexCount = static_cast<int>(wireIndices.size());

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vboPositions);
    glBufferData(GL_ARRAY_BUFFER, positions.size() * sizeof(float), positions.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    glBindBuffer(GL_ARRAY_BUFFER, m_vboNormals);
    glBufferData(GL_ARRAY_BUFFER, normals.size() * sizeof(float), normals.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 0, nullptr);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboIndices);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, faceIndices.size() * sizeof(unsigned int),
                 faceIndices.data(), GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboWireframe);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, wireIndices.size() * sizeof(unsigned int),
                 wireIndices.data(), GL_DYNAMIC_DRAW);

    glBindVertexArray(0);
}

void Renderer::render(const PhysicsEngine& engine, bool drawWireframe, bool drawFaces) {
    (void)engine;
    float view[16], proj[16];
    m_camera.updateMatrices(view, proj);

    glUseProgram(m_shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(m_shaderProgram, "uView"), 1, GL_FALSE, view);
    glUniformMatrix4fv(glGetUniformLocation(m_shaderProgram, "uProj"), 1, GL_FALSE, proj);

    glUniform3f(glGetUniformLocation(m_shaderProgram, "uLightDir"), 0.5f, 1.0f, 0.3f);
    glUniform3f(glGetUniformLocation(m_shaderProgram, "uCameraPos"),
                m_camera.position.x, m_camera.position.y, m_camera.position.z);

    glBindVertexArray(m_vao);

    if (drawFaces) {
        glUniform1i(glGetUniformLocation(m_shaderProgram, "uRenderMode"), 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboIndices);
        glDrawElements(GL_TRIANGLES, m_faceIndexCount, GL_UNSIGNED_INT, nullptr);
    }

    if (drawWireframe) {
        glUniform1i(glGetUniformLocation(m_shaderProgram, "uRenderMode"), 1);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_eboWireframe);
        glDisable(GL_DEPTH_TEST);
        glDrawElements(GL_LINES, m_wireIndexCount, GL_UNSIGNED_INT, nullptr);
        glEnable(GL_DEPTH_TEST);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}

Camera& Renderer::getCamera() { return m_camera; }
const Camera& Renderer::getCamera() const { return m_camera; }

Vec3 Renderer::unproject(float screenX, float screenY, int winWidth, int winHeight) const {
    return m_camera.screenToWorld(screenX, screenY, winWidth, winHeight);
}
