#include "PhysicsEngine.h"
#include <cmath>
#include <algorithm>

Vec3::Vec3() : x(0.0f), y(0.0f), z(0.0f) {}
Vec3::Vec3(float x, float y, float z) : x(x), y(y), z(z) {}

Vec3 Vec3::operator+(const Vec3& other) const {
    return Vec3(x + other.x, y + other.y, z + other.z);
}
Vec3 Vec3::operator-(const Vec3& other) const {
    return Vec3(x - other.x, y - other.y, z - other.z);
}
Vec3 Vec3::operator*(float s) const {
    return Vec3(x * s, y * s, z * s);
}
Vec3 Vec3::operator/(float s) const {
    return Vec3(x / s, y / s, z / s);
}
Vec3& Vec3::operator+=(const Vec3& other) {
    x += other.x; y += other.y; z += other.z;
    return *this;
}
Vec3& Vec3::operator-=(const Vec3& other) {
    x -= other.x; y -= other.y; z -= other.z;
    return *this;
}
Vec3& Vec3::operator*=(float s) {
    x *= s; y *= s; z *= s;
    return *this;
}

float Vec3::length() const {
    return std::sqrt(x * x + y * y + z * z);
}
float Vec3::lengthSq() const {
    return x * x + y * y + z * z;
}
Vec3 Vec3::normalized() const {
    float len = length();
    if (len < 1e-8f) return Vec3(0, 0, 0);
    return *this / len;
}
float Vec3::dot(const Vec3& other) const {
    return x * other.x + y * other.y + z * other.z;
}
Vec3 Vec3::cross(const Vec3& other) const {
    return Vec3(
        y * other.z - z * other.y,
        z * other.x - x * other.z,
        x * other.y - y * other.x
    );
}

Particle::Particle()
    : position(0, 0, 0), prevPosition(0, 0, 0), velocity(0, 0, 0),
      accumulatedForce(0, 0, 0), mass(1.0f), pinned(false) {}

Particle::Particle(const Vec3& pos, float m, bool pin)
    : position(pos), prevPosition(pos), velocity(0, 0, 0),
      accumulatedForce(0, 0, 0), mass(m), pinned(pin) {}

Spring::Spring()
    : indexA(-1), indexB(-1), restLength(0), stiffness(100.0f), damping(0.01f), maxStretchRatio(1.3f), active(true) {}

Spring::Spring(int a, int b, float rest, float stiff, float damp, float maxStretch)
    : indexA(a), indexB(b), restLength(rest), stiffness(stiff), damping(damp), maxStretchRatio(maxStretch), active(true) {}

SphereCollider::SphereCollider()
    : center(0, 0, 0), radius(0.5f) {}

SphereCollider::SphereCollider(const Vec3& c, float r)
    : center(c), radius(r) {}

PlaneCollider::PlaneCollider()
    : normal(0, 1, 0), distance(0) {}

PlaneCollider::PlaneCollider(const Vec3& n, float d)
    : normal(n.normalized()), distance(d) {}

PhysicsEngine::PhysicsEngine()
    : m_gravity(0.0f, -9.81f, 0.0f),
      m_globalDamping(0.995f),
      m_gridWidth(0),
      m_gridHeight(0),
      m_draggedParticle(-1),
      m_hasDragged(false),
      m_dragTarget(0, 0, 0),
      m_hasDragTarget(false),
      m_maxParticleSpeed(15.0f),
      m_maxDragSpeed(8.0f),
      m_springMaxStretch(1.3f),
      m_windEnabled(false),
      m_windDirection(1.0f, 0.2f, 0.3f),
      m_windStrength(5.0f),
      m_windTurbulence(1.0f),
      m_windTime(0.0f),
      m_windNoiseScale(0.5f) {}

PhysicsEngine::~PhysicsEngine() {}

void PhysicsEngine::createClothGrid(int width, int height, float spacing,
                                    const Vec3& origin) {
    m_particles.clear();
    m_springs.clear();
    m_structuralIndices.clear();

    m_gridWidth = width;
    m_gridHeight = height;

    m_particles.reserve(width * height);
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            Vec3 pos(
                origin.x + static_cast<float>(i) * spacing,
                origin.y - static_cast<float>(j) * spacing,
                origin.z
            );
            m_particles.emplace_back(pos, 0.1f);
        }
    }

    auto idx = [width](int i, int j) { return j * width + i; };

    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            if (i + 1 < width) {
                int a = idx(i, j);
                int b = idx(i + 1, j);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 800.0f, 0.02f, m_springMaxStretch);
                m_structuralIndices.push_back({a, b});
            }
            if (j + 1 < height) {
                int a = idx(i, j);
                int b = idx(i, j + 1);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 800.0f, 0.02f, m_springMaxStretch);
                m_structuralIndices.push_back({a, b});
            }
            if (i + 1 < width && j + 1 < height) {
                int a = idx(i, j);
                int b = idx(i + 1, j + 1);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 400.0f, 0.01f, m_springMaxStretch);
            }
            if (i > 0 && j + 1 < height) {
                int a = idx(i, j);
                int b = idx(i - 1, j + 1);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 400.0f, 0.01f, m_springMaxStretch);
            }
            if (i + 2 < width) {
                int a = idx(i, j);
                int b = idx(i + 2, j);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 200.0f, 0.005f, m_springMaxStretch);
            }
            if (j + 2 < height) {
                int a = idx(i, j);
                int b = idx(i, j + 2);
                float len = (m_particles[a].position - m_particles[b].position).length();
                m_springs.emplace_back(a, b, len, 200.0f, 0.005f, m_springMaxStretch);
            }
        }
    }

    for (int i = 0; i < width; ++i) {
        m_particles[idx(i, 0)].pinned = true;
    }
}

void PhysicsEngine::setGravity(const Vec3& g) { m_gravity = g; }
Vec3 PhysicsEngine::getGravity() const { return m_gravity; }

void PhysicsEngine::setDamping(float d) { m_globalDamping = d; }
float PhysicsEngine::getDamping() const { return m_globalDamping; }

void PhysicsEngine::setMaxParticleSpeed(float speed) { m_maxParticleSpeed = speed; }
float PhysicsEngine::getMaxParticleSpeed() const { return m_maxParticleSpeed; }

void PhysicsEngine::setMaxDragSpeed(float speed) { m_maxDragSpeed = speed; }
float PhysicsEngine::getMaxDragSpeed() const { return m_maxDragSpeed; }

void PhysicsEngine::setSpringMaxStretch(float ratio) {
    m_springMaxStretch = std::max(1.01f, ratio);
    for (auto& s : m_springs) {
        s.maxStretchRatio = m_springMaxStretch;
    }
}
float PhysicsEngine::getSpringMaxStretch() const { return m_springMaxStretch; }

void PhysicsEngine::setWindEnabled(bool enabled) { m_windEnabled = enabled; }
bool PhysicsEngine::getWindEnabled() const { return m_windEnabled; }

void PhysicsEngine::setWindDirection(const Vec3& dir) {
    m_windDirection = dir.normalized();
}
Vec3 PhysicsEngine::getWindDirection() const { return m_windDirection; }

void PhysicsEngine::setWindStrength(float strength) { m_windStrength = strength; }
float PhysicsEngine::getWindStrength() const { return m_windStrength; }

void PhysicsEngine::setWindTurbulence(float amount) { m_windTurbulence = amount; }
float PhysicsEngine::getWindTurbulence() const { return m_windTurbulence; }

void PhysicsEngine::addSphereCollider(const Vec3& center, float radius) {
    m_sphereColliders.emplace_back(center, radius);
}

void PhysicsEngine::addPlaneCollider(const Vec3& normal, float distance) {
    m_planeColliders.emplace_back(normal, distance);
}

void PhysicsEngine::pinParticle(int index) {
    if (index >= 0 && index < static_cast<int>(m_particles.size())) {
        m_particles[index].pinned = true;
    }
}

void PhysicsEngine::unpinParticle(int index) {
    if (index >= 0 && index < static_cast<int>(m_particles.size())) {
        m_particles[index].pinned = false;
    }
}

int PhysicsEngine::findNearestParticle(const Vec3& worldPos, float maxDist) const {
    int nearest = -1;
    float minDistSq = maxDist * maxDist;
    for (size_t i = 0; i < m_particles.size(); ++i) {
        float d = (m_particles[i].position - worldPos).lengthSq();
        if (d < minDistSq) {
            minDistSq = d;
            nearest = static_cast<int>(i);
        }
    }
    return nearest;
}

void PhysicsEngine::setDraggedParticle(int index, const Vec3& targetPos) {
    if (index >= 0 && index < static_cast<int>(m_particles.size())) {
        m_draggedParticle = index;
        m_hasDragged = true;
        m_hasDragTarget = true;
        m_dragTarget = targetPos;
    }
}

void PhysicsEngine::releaseDraggedParticle() {
    m_draggedParticle = -1;
    m_hasDragged = false;
    m_hasDragTarget = false;
}

int PhysicsEngine::getDraggedParticleIndex() const {
    return m_hasDragged ? m_draggedParticle : -1;
}

bool PhysicsEngine::segmentIntersectsSpring(const Vec3& p1, const Vec3& p2,
                                             const Vec3& a, const Vec3& b,
                                             float thickness) const {
    Vec3 u = p2 - p1;
    Vec3 v = b - a;
    Vec3 w = p1 - a;

    float aDot = u.dot(u);
    float bDot = v.dot(v);
    float cDot = u.dot(v);
    float dDot = u.dot(w);
    float eDot = v.dot(w);

    float denom = aDot * bDot - cDot * cDot;
    if (std::abs(denom) < 1e-8f) {
        Vec3 delta = a - p1;
        float len = delta.length();
        return len < thickness;
    }

    float s = (cDot * eDot - bDot * dDot) / denom;
    float t = (aDot * eDot - cDot * dDot) / denom;

    s = std::max(0.0f, std::min(1.0f, s));
    t = std::max(0.0f, std::min(1.0f, t));

    Vec3 closestLine = p1 + u * s;
    Vec3 closestSpring = a + v * t;
    float dist = (closestLine - closestSpring).length();

    return dist < thickness;
}

int PhysicsEngine::cutCloth(const Vec3& lineStart, const Vec3& lineEnd, float thickness) {
    int cutCount = 0;
    for (auto& s : m_springs) {
        if (!s.active) continue;
        const Particle& a = m_particles[s.indexA];
        const Particle& b = m_particles[s.indexB];
        if (segmentIntersectsSpring(lineStart, lineEnd, a.position, b.position, thickness)) {
            s.active = false;
            cutCount++;
        }
    }
    return cutCount;
}

void PhysicsEngine::repairCloth() {
    for (auto& s : m_springs) {
        s.active = true;
    }
}

void PhysicsEngine::step(float dt, int iterations) {
    m_windTime += dt;
    updateDraggedParticle(dt);
    applyForces(dt);
    if (m_windEnabled) {
        applyWind(dt);
    }
    integrateVerlet(dt);
    clampVelocities();
    for (int i = 0; i < iterations; ++i) {
        solveConstraints();
        handleCollisions();
    }
}

void PhysicsEngine::applyForces(float dt) {
    for (auto& p : m_particles) {
        if (p.pinned) continue;
        p.accumulatedForce += m_gravity * p.mass;
    }

    for (const auto& s : m_springs) {
        if (!s.active) continue;
        Particle& a = m_particles[s.indexA];
        Particle& b = m_particles[s.indexB];

        Vec3 delta = b.position - a.position;
        float dist = delta.length();
        if (dist < 1e-8f) continue;

        float maxAllowedStretch = s.restLength * (s.maxStretchRatio - 1.0f);
        float stretch = dist - s.restLength;
        if (stretch > maxAllowedStretch) stretch = maxAllowedStretch;
        if (stretch < -maxAllowedStretch * 0.5f) stretch = -maxAllowedStretch * 0.5f;

        Vec3 forceDir = delta / dist;

        Vec3 relVel = b.velocity - a.velocity;
        float dampForce = s.damping * relVel.dot(forceDir);

        Vec3 springForce = forceDir * (s.stiffness * stretch + dampForce);

        if (!a.pinned) a.accumulatedForce += springForce;
        if (!b.pinned) b.accumulatedForce -= springForce;
    }
    (void)dt;
}

void PhysicsEngine::integrateVerlet(float dt) {
    float damp = m_globalDamping;
    for (auto& p : m_particles) {
        if (p.pinned) {
            p.accumulatedForce = Vec3(0, 0, 0);
            continue;
        }

        Vec3 accel = p.accumulatedForce / p.mass;
        Vec3 cur = p.position;

        p.position = cur + (cur - p.prevPosition) * damp + accel * dt * dt;
        p.prevPosition = cur;
        p.velocity = (p.position - p.prevPosition) / dt;
        p.accumulatedForce = Vec3(0, 0, 0);
    }
}

void PhysicsEngine::solveConstraints() {
    for (const auto& s : m_springs) {
        if (!s.active) continue;
        Particle& a = m_particles[s.indexA];
        Particle& b = m_particles[s.indexB];

        Vec3 delta = b.position - a.position;
        float dist = delta.length();
        if (dist < 1e-8f) continue;

        float maxLength = s.restLength * s.maxStretchRatio;
        float minLength = s.restLength * 0.3f;

        if (dist > maxLength) {
            Vec3 dir = delta / dist;
            Vec3 midPoint = (a.position + b.position) * 0.5f;

            if (!a.pinned && !b.pinned) {
                a.position = midPoint - dir * maxLength * 0.5f;
                b.position = midPoint + dir * maxLength * 0.5f;
            } else if (!a.pinned) {
                a.position = b.position - dir * maxLength;
            } else if (!b.pinned) {
                b.position = a.position + dir * maxLength;
            }
        } else if (dist < minLength) {
            Vec3 dir = delta / dist;
            Vec3 midPoint = (a.position + b.position) * 0.5f;

            if (!a.pinned && !b.pinned) {
                a.position = midPoint - dir * minLength * 0.5f;
                b.position = midPoint + dir * minLength * 0.5f;
            } else if (!a.pinned) {
                a.position = b.position - dir * minLength;
            } else if (!b.pinned) {
                b.position = a.position + dir * minLength;
            }
        } else {
            float diff = (dist - s.restLength) / dist;
            Vec3 correction = delta * (0.5f * diff);

            if (!a.pinned && !b.pinned) {
                a.position += correction;
                b.position -= correction;
            } else if (!a.pinned) {
                a.position += correction * 2.0f;
            } else if (!b.pinned) {
                b.position -= correction * 2.0f;
            }
        }
    }
}

void PhysicsEngine::handleCollisions() {
    for (auto& p : m_particles) {
        if (p.pinned) continue;

        for (const auto& sc : m_sphereColliders) {
            Vec3 toCenter = p.position - sc.center;
            float dist = toCenter.length();
            if (dist < sc.radius && dist > 1e-8f) {
                Vec3 normal = toCenter / dist;
                p.position = sc.center + normal * sc.radius;
                Vec3 vel = p.velocity;
                float vn = vel.dot(normal);
                if (vn < 0.0f) {
                    p.velocity = vel - normal * vn * 1.5f;
                    p.prevPosition = p.position - p.velocity * 0.016f;
                }
            }
        }

        for (const auto& pc : m_planeColliders) {
            float penetration = p.position.dot(pc.normal) - pc.distance;
            if (penetration < 0.0f) {
                p.position -= pc.normal * penetration;
                float vn = p.velocity.dot(pc.normal);
                if (vn < 0.0f) {
                    p.velocity -= pc.normal * vn * 1.3f;
                    p.prevPosition = p.position - p.velocity * 0.016f;
                }
            }
        }
    }
}

const std::vector<Particle>& PhysicsEngine::getParticles() const {
    return m_particles;
}

const std::vector<Spring>& PhysicsEngine::getSprings() const {
    return m_springs;
}

const std::vector<std::array<int, 2>>& PhysicsEngine::getStructuralIndices() const {
    return m_structuralIndices;
}

int PhysicsEngine::getGridWidth() const { return m_gridWidth; }
int PhysicsEngine::getGridHeight() const { return m_gridHeight; }

void PhysicsEngine::updateDraggedParticle(float dt) {
    if (!m_hasDragged || m_draggedParticle < 0 || !m_hasDragTarget) return;

    Particle& p = m_particles[m_draggedParticle];
    Vec3 toTarget = m_dragTarget - p.position;
    float dist = toTarget.length();

    if (dist < 1e-4f) {
        p.prevPosition = p.position;
        p.velocity = Vec3(0, 0, 0);
        return;
    }

    float maxMove = m_maxDragSpeed * dt;
    if (dist > maxMove) {
        Vec3 dir = toTarget / dist;
        Vec3 newPos = p.position + dir * maxMove;
        p.prevPosition = p.position;
        p.position = newPos;
        p.velocity = dir * m_maxDragSpeed;
    } else {
        p.prevPosition = p.position;
        p.position = m_dragTarget;
        p.velocity = toTarget / dt;
    }
    p.accumulatedForce = Vec3(0, 0, 0);
}

void PhysicsEngine::clampVelocities() {
    float maxSpeedSq = m_maxParticleSpeed * m_maxParticleSpeed;
    for (auto& p : m_particles) {
        if (p.pinned) continue;

        float speedSq = p.velocity.lengthSq();
        if (speedSq > maxSpeedSq) {
            float scale = m_maxParticleSpeed / std::sqrt(speedSq);
            p.velocity *= scale;
            Vec3 delta = p.position - p.prevPosition;
            p.prevPosition = p.position - delta * scale;
        }

        float maxDisp = m_maxParticleSpeed * (1.0f / 120.0f) * 3.0f;
        float maxDispSq = maxDisp * maxDisp;
        Vec3 delta = p.position - p.prevPosition;
        if (delta.lengthSq() > maxDispSq) {
            Vec3 dir = delta.normalized();
            p.position = p.prevPosition + dir * maxDisp;
            p.velocity = dir * m_maxParticleSpeed * 0.5f;
        }
    }
}

float PhysicsEngine::windNoise(float x, float y, float z) const {
    float sum = 0.0f;
    float amp = 1.0f;
    float freq = m_windNoiseScale;
    float maxAmp = 0.0f;

    for (int oct = 0; oct < 3; ++oct) {
        float px = x * freq + m_windTime * 0.3f * (oct + 1);
        float py = y * freq + m_windTime * 0.17f * (oct + 1);
        float pz = z * freq;

        float n = std::sin(px * 1.3f + py * 0.7f) * std::cos(py * 1.1f + pz * 0.9f)
                + std::sin(py * 1.5f + pz * 0.5f) * std::cos(px * 0.8f + pz * 1.2f)
                + std::sin(px * py * 0.1f);

        sum += n * amp;
        maxAmp += amp;
        amp *= 0.5f;
        freq *= 2.0f;
    }

    return maxAmp > 0.0f ? sum / maxAmp : 0.0f;
}

void PhysicsEngine::applyWind(float dt) {
    Vec3 windBase = m_windDirection * m_windStrength;

    for (size_t i = 0; i < m_particles.size(); ++i) {
        auto& p = m_particles[i];
        if (p.pinned) continue;

        Vec3 pos = p.position;
        float nx = windNoise(pos.x, pos.y, pos.z);
        float ny = windNoise(pos.y, pos.z + 100.0f, pos.x);
        float nz = windNoise(pos.z, pos.x + 200.0f, pos.y);

        Vec3 turbulence(nx, ny, nz);
        turbulence = turbulence * m_windTurbulence * m_windStrength * 0.5f;

        float pulse = 0.5f + 0.5f * std::sin(m_windTime * 0.8f + pos.x * 0.3f);

        Vec3 windForce = windBase * (0.7f + pulse * 0.3f) + turbulence;

        if (static_cast<int>(i) == m_draggedParticle && m_hasDragged) continue;

        p.accumulatedForce += windForce * p.mass;
    }
    (void)dt;
}
