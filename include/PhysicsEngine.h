#pragma once

#include <vector>
#include <array>

struct Vec3 {
    float x, y, z;

    Vec3();
    Vec3(float x, float y, float z);

    Vec3  operator+(const Vec3& other) const;
    Vec3  operator-(const Vec3& other) const;
    Vec3  operator*(float s) const;
    Vec3  operator/(float s) const;
    Vec3& operator+=(const Vec3& other);
    Vec3& operator-=(const Vec3& other);
    Vec3& operator*=(float s);

    float  length() const;
    float  lengthSq() const;
    Vec3   normalized() const;
    float  dot(const Vec3& other) const;
    Vec3   cross(const Vec3& other) const;
};

struct Particle {
    Vec3 position;
    Vec3 prevPosition;
    Vec3 velocity;
    Vec3 accumulatedForce;
    float mass;
    bool  pinned;

    Particle();
    Particle(const Vec3& pos, float m, bool pin = false);
};

struct Spring {
    int   indexA;
    int   indexB;
    float restLength;
    float stiffness;
    float damping;
    float maxStretchRatio;
    bool  active;

    Spring();
    Spring(int a, int b, float rest, float stiff, float damp = 0.01f, float maxStretch = 1.3f);
};

struct SphereCollider {
    Vec3  center;
    float radius;

    SphereCollider();
    SphereCollider(const Vec3& c, float r);
};

struct PlaneCollider {
    Vec3  normal;
    float distance;

    PlaneCollider();
    PlaneCollider(const Vec3& n, float d);
};

class PhysicsEngine {
public:
    PhysicsEngine();
    ~PhysicsEngine();

    void createClothGrid(int width, int height, float spacing,
                         const Vec3& origin = Vec3(-5.0f, 5.0f, 0.0f));

    void setGravity(const Vec3& g);
    Vec3 getGravity() const;

    void setDamping(float d);
    float getDamping() const;

    void setMaxParticleSpeed(float speed);
    float getMaxParticleSpeed() const;

    void setMaxDragSpeed(float speed);
    float getMaxDragSpeed() const;

    void setSpringMaxStretch(float ratio);
    float getSpringMaxStretch() const;

    void setWindEnabled(bool enabled);
    bool getWindEnabled() const;
    void setWindDirection(const Vec3& dir);
    Vec3 getWindDirection() const;
    void setWindStrength(float strength);
    float getWindStrength() const;
    void setWindTurbulence(float amount);
    float getWindTurbulence() const;

    void addSphereCollider(const Vec3& center, float radius);
    void addPlaneCollider(const Vec3& normal, float distance);

    void pinParticle(int index);
    void unpinParticle(int index);

    int  findNearestParticle(const Vec3& worldPos, float maxDist = 1.0f) const;
    void setDraggedParticle(int index, const Vec3& targetPos);
    void releaseDraggedParticle();
    int  getDraggedParticleIndex() const;

    int  cutCloth(const Vec3& lineStart, const Vec3& lineEnd, float thickness = 0.15f);
    void repairCloth();

    void step(float dt, int iterations = 5);

    const std::vector<Particle>& getParticles() const;
    const std::vector<Spring>&   getSprings() const;
    const std::vector<std::array<int, 2>>& getStructuralIndices() const;
    int   getGridWidth() const;
    int   getGridHeight() const;

private:
    void applyForces(float dt);
    void integrateVerlet(float dt);
    void solveConstraints();
    void handleCollisions();
    void clampVelocities();
    void updateDraggedParticle(float dt);
    void applyWind(float dt);
    float windNoise(float x, float y, float z) const;
    bool segmentIntersectsSpring(const Vec3& p1, const Vec3& p2,
                                 const Vec3& a, const Vec3& b,
                                 float thickness) const;

    std::vector<Particle>         m_particles;
    std::vector<Spring>           m_springs;
    std::vector<std::array<int, 2>> m_structuralIndices;
    std::vector<SphereCollider>   m_sphereColliders;
    std::vector<PlaneCollider>    m_planeColliders;

    Vec3  m_gravity;
    float m_globalDamping;
    int   m_gridWidth;
    int   m_gridHeight;
    int   m_draggedParticle;
    bool  m_hasDragged;
    Vec3  m_dragTarget;
    bool  m_hasDragTarget;
    float m_maxParticleSpeed;
    float m_maxDragSpeed;
    float m_springMaxStretch;

    bool  m_windEnabled;
    Vec3  m_windDirection;
    float m_windStrength;
    float m_windTurbulence;
    float m_windTime;
    float m_windNoiseScale;
};
