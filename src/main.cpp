#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <string>
#include <chrono>

#include "PhysicsEngine.h"
#include "Renderer.h"

struct AppState {
    PhysicsEngine* physics;
    Renderer*      renderer;
    bool           dragging;
    bool           orbiting;
    bool           cutting;
    bool           cutMode;
    double         lastMouseX;
    double         lastMouseY;
    int            draggedParticle;
    bool           wireframe;
    bool           faces;
    Vec3           cutStart;
    Vec3           cutEnd;
    bool           hasCutStart;
    bool           windEnabled;
};

static void errorCallback(int error, const char* description) {
    std::cerr << "GLFW Error " << error << ": " << description << std::endl;
}

static void framebufferSizeCallback(GLFWwindow* window, int width, int height) {
    AppState* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (state && state->renderer) {
        state->renderer->setViewport(width, height);
    }
}

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    AppState* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state) return;

    double mx, my;
    glfwGetCursorPos(window, &mx, &my);

    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);
    Vec3 world = state->renderer->unproject(
        static_cast<float>(mx),
        static_cast<float>(my),
        winW, winH
    );

    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            if (state->cutMode) {
                state->cutStart = world;
                state->cutEnd = world;
                state->hasCutStart = true;
                state->cutting = true;
            } else if (!(mods & GLFW_MOD_ALT)) {
                int idx = state->physics->findNearestParticle(world, 2.0f);
                if (idx >= 0) {
                    state->dragging = true;
                    state->draggedParticle = idx;
                    state->physics->setDraggedParticle(idx, world);
                }
            }
        } else if (action == GLFW_RELEASE) {
            if (state->cutting && state->hasCutStart) {
                state->physics->cutCloth(state->cutStart, world, 0.2f);
                state->cutting = false;
                state->hasCutStart = false;
            }
            if (state->dragging) {
                state->physics->releaseDraggedParticle();
                state->dragging = false;
                state->draggedParticle = -1;
            }
        }
    }

    if (button == GLFW_MOUSE_BUTTON_LEFT && (mods & GLFW_MOD_ALT)) {
        state->orbiting = (action == GLFW_PRESS);
    } else if (button == GLFW_MOUSE_BUTTON_RIGHT) {
        state->orbiting = (action == GLFW_PRESS);
    }

    state->lastMouseX = mx;
    state->lastMouseY = my;
    (void)mods;
}

static void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    AppState* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state) return;

    double dx = xpos - state->lastMouseX;
    double dy = ypos - state->lastMouseY;

    if (state->orbiting) {
        state->renderer->getCamera().orbit(
            static_cast<float>(dx),
            static_cast<float>(dy)
        );
    }

    if (state->cutting && state->hasCutStart) {
        int winW, winH;
        glfwGetWindowSize(window, &winW, &winH);
        Vec3 world = state->renderer->unproject(
            static_cast<float>(xpos),
            static_cast<float>(ypos),
            winW, winH
        );
        state->cutEnd = world;
    }

    if (state->dragging && state->draggedParticle >= 0) {
        int winW, winH;
        glfwGetWindowSize(window, &winW, &winH);
        Vec3 world = state->renderer->unproject(
            static_cast<float>(xpos),
            static_cast<float>(ypos),
            winW, winH
        );
        state->physics->setDraggedParticle(state->draggedParticle, world);
    }

    state->lastMouseX = xpos;
    state->lastMouseY = ypos;
}

static void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    AppState* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (state && state->renderer) {
        state->renderer->getCamera().zoom(static_cast<float>(-yoffset * 50.0));
    }
    (void)xoffset;
}

static void keyCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    AppState* state = static_cast<AppState*>(glfwGetWindowUserPointer(window));
    if (!state) return;

    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_ESCAPE:
                glfwSetWindowShouldClose(window, GLFW_TRUE);
                break;
            case GLFW_KEY_R:
                state->physics->createClothGrid(25, 20, 0.5f, Vec3(-6.0f, 6.0f, 0.0f));
                break;
            case GLFW_KEY_W:
                state->wireframe = !state->wireframe;
                break;
            case GLFW_KEY_F:
                state->faces = !state->faces;
                break;
            case GLFW_KEY_C:
                state->cutMode = !state->cutMode;
                break;
            case GLFW_KEY_V:
                state->physics->repairCloth();
                break;
            case GLFW_KEY_G:
                state->windEnabled = !state->windEnabled;
                state->physics->setWindEnabled(state->windEnabled);
                break;
            case GLFW_KEY_SPACE: {
                Vec3 g = state->physics->getGravity();
                if (g.lengthSq() > 1e-4f) {
                    state->physics->setGravity(Vec3(0, 0, 0));
                } else {
                    state->physics->setGravity(Vec3(0, -9.81f, 0));
                }
                break;
            }
            default:
                break;
        }
    }
    (void)scancode;
    (void)mods;
}

int main() {
    glfwSetErrorCallback(errorCallback);
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    const int winW = 1280;
    const int winH = 720;

    GLFWwindow* window = glfwCreateWindow(winW, winH, "Cloth Simulation - Verlet Integration", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    PhysicsEngine physics;
    physics.createClothGrid(25, 20, 0.5f, Vec3(-6.0f, 6.0f, 0.0f));
    physics.setGravity(Vec3(0.0f, -9.81f, 0.0f));
    physics.setDamping(0.995f);
    physics.addSphereCollider(Vec3(0.0f, -2.0f, 0.0f), 2.0f);
    physics.addPlaneCollider(Vec3(0.0f, 1.0f, 0.0f), -6.0f);
    physics.setWindDirection(Vec3(1.0f, 0.2f, 0.3f));
    physics.setWindStrength(8.0f);
    physics.setWindTurbulence(1.0f);

    Renderer renderer;
    if (!renderer.init(winW, winH, "shaders")) {
        std::cerr << "Failed to initialize renderer" << std::endl;
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }
    renderer.setViewport(winW, winH);

    AppState state;
    state.physics = &physics;
    state.renderer = &renderer;
    state.dragging = false;
    state.orbiting = false;
    state.cutting = false;
    state.cutMode = false;
    state.lastMouseX = 0;
    state.lastMouseY = 0;
    state.draggedParticle = -1;
    state.wireframe = true;
    state.faces = true;
    state.cutStart = Vec3();
    state.cutEnd = Vec3();
    state.hasCutStart = false;
    state.windEnabled = false;

    glfwSetWindowUserPointer(window, &state);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetKeyCallback(window, keyCallback);

    auto lastTime = std::chrono::high_resolution_clock::now();
    const float fixedDt = 1.0f / 120.0f;
    float accumulator = 0.0f;

    int frameCount = 0;
    auto fpsTime = lastTime;

    while (!glfwWindowShouldClose(window)) {
        auto currentTime = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - lastTime).count();
        lastTime = currentTime;
        deltaTime = std::min(deltaTime, 0.05f);

        accumulator += deltaTime;
        while (accumulator >= fixedDt) {
            physics.step(fixedDt, 3);
            accumulator -= fixedDt;
        }

        renderer.updateBuffers(physics);
        renderer.clear(0.85f, 0.88f, 0.92f, 1.0f);
        renderer.render(physics, state.wireframe, state.faces);

        glfwSwapBuffers(window);
        glfwPollEvents();

        frameCount++;
        float fpsElapsed = std::chrono::duration<float>(currentTime - fpsTime).count();
        if (fpsElapsed >= 1.0f) {
            std::string title = "Cloth Sim - FPS: " + std::to_string(frameCount);
            title += state.cutMode ? " | Mode: CUT" : " | Mode: DRAG";
            title += state.windEnabled ? " | Wind: ON" : " | Wind: OFF";
            glfwSetWindowTitle(window, title.c_str());
            frameCount = 0;
            fpsTime = currentTime;
        }
    }

    renderer.shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
