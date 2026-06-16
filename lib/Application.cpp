#include <iostream>
#include "../include/Application.h"
#include "../include/Primitives.h"

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

static void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    auto app = static_cast<Application*>(glfwGetWindowUserPointer(window));
    app->getHandler().handleMouse(xpos, ypos);
}

Application::Application(int width, int height, const char* title)
    : m_width(width), m_height(height), m_input(m_camera)
{
    initWindow(width, height, title);
    initScene();
}

Application::~Application() {
    glfwTerminate();
}

void Application::initWindow(int width, int height, const char* title) {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    m_window = glfwCreateWindow(width, height, title, nullptr, nullptr);
    glfwMakeContextCurrent(m_window);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    glfwSetWindowUserPointer(m_window, this);

    glfwSetFramebufferSizeCallback(m_window, framebuffer_size_callback);
    glfwSetCursorPosCallback(m_window, mouse_callback);

    glfwSetInputMode(m_window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_DEPTH_TEST);
}

void Application::initScene() {
    // Initialize Resources
    std::vector<Vertex> cubeVerts(
        std::begin(Primitives::cubeVertices),
        std::end(Primitives::cubeVertices)
    );

    std::vector<unsigned int> cubeInds(
        std::begin(Primitives::cubeIndices),
        std::end(Primitives::cubeIndices)
    );

    m_cubeMesh = std::make_unique<Mesh>(cubeVerts, cubeInds);
    m_monkeyModel = std::make_unique<Model>("resources/monkey/monkey.obj");
    m_sofaModel = std::make_unique<Model>("resources/sofa/uploads_files_2769712_Couch+William+302.obj");

    m_diffuseMap = std::make_unique<Texture>("resources/wall-7-granite-DIFFUSE.jpg");
    m_specularMap = std::make_unique<Texture>("resources/wall-7-granite-DIFFUSE.jpg");

    m_objectShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/objectShader.fs");
    m_lightShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/lightShader.fs");

    // Light
    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_lightShader.get(),
        .position = vec3{-1.0f, 2.5f, -2.0f},
        .rotation = quat::fromAxisAngle(vec3{0.0f, 1.0f, 0.0f}, radians(45.0f)),
        .scale = vec3{0.5f, 0.5f, 0.5f},
        .color = vec3{1.0f, 1.0f, 1.0f}
        });

    // Primitive Cube
    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .position = vec3{0.0f, 0.0f, 0.0f},
        .rotation = quat::fromAxisAngle(vec3{1.0f, 0.0f, 0.0f}, 0.0f),
        .scale = vec3{1.0f, 1.0f, 1.0f},
        .color = vec3{1.0f, 0.5f, 0.31f}
        });

    // Monkey Model
    m_sceneObjects.push_back({
        .mesh = nullptr,
        .model = m_monkeyModel.get(),
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .position = vec3{0.0f, 0.0f, -5.0f},
        .rotation = quat::fromAxisAngle(vec3{0.0f, 1.0f, 0.0f}, 0.0f),
        .scale = vec3{1.0f, 1.0f, 1.0f},
        .color = vec3{1.0f, 1.0f, 1.0f}
        });

    // Sofa Model
    m_sceneObjects.push_back({
        .mesh = nullptr,
        .model = m_sofaModel.get(),
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .position = vec3{-3.0f, 1.0f, -1.0f},
        .rotation = quat::fromAxisAngle(vec3{0.0f, 1.0f, 0.0f}, 0.0f),
        .scale = vec3{1.0f, 1.0f, 1.0f},
        .color = vec3{1.0f, 1.0f, 1.0f}
        });
}

void Application::run() {
    while (!glfwWindowShouldClose(m_window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        m_deltaTime = currentFrame - m_lastFrame;
        m_lastFrame = currentFrame;

        handleInput(m_deltaTime);

        render();
        updatePerformanceCounter();

        glfwSwapBuffers(m_window);
        glfwPollEvents();
    }
}

void Application::handleInput(float deltaTime) {
    m_input.handleKeyboard(m_window, deltaTime);
}

void Application::render() {
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    mat4 view = mat4::lookAt(m_camera.position, m_camera.position + m_camera.front(), m_camera.up());

    int w, h;
    glfwGetFramebufferSize(m_window, &w, &h);
    mat4 projection = mat4::perspective((float)w / (float)h, radians(45.0f), 0.1f, 100.0f);

    vec3 lightPos = m_sceneObjects[0].position;

    for (auto& obj : m_sceneObjects) {
        obj.shader->use();
        obj.shader->setMat4("uModel", obj.getModelMatrix());
        obj.shader->setMat4("uView", view);
        obj.shader->setMat4("uProjection", projection);
        
        if (obj.shader == m_objectShader.get()) {

            if (obj.mesh) {
                obj.shader->setInt("uMaterial.diffuse", 0);
                obj.diffuseMap->bind(0);
                obj.shader->setInt("uMaterial.specular", 1);
                obj.specularMap->bind(1);
            }

            obj.shader->setFloat("uMaterial.shininess", 16.0f);

            obj.shader->setVec3("uLight.position", lightPos);
            obj.shader->setVec3("uLight.ambient", vec3{ 0.2f, 0.2f, 0.2f });
            obj.shader->setVec3("uLight.diffuse", vec3{ 0.5f, 0.5f, 0.5f });
            obj.shader->setVec3("uLight.specular", vec3{ 1.0f, 1.0f, 1.0f });

            obj.shader->setFloat("uLight.constant", 1.0f);
            obj.shader->setFloat("uLight.linear", 0.09f);
            obj.shader->setFloat("uLight.quadratic", 0.032f);

            obj.shader->setVec3("uCameraPos", m_camera.position);
        }
        else if (obj.shader == m_lightShader.get()) {
            obj.shader->setVec3("uObjectColor", obj.color);
        }

        if (obj.model) {
            obj.model->draw(obj.shader);
        }
        else if (obj.mesh) {
            obj.mesh->draw(obj.shader);
        }
    }
}

void Application::updatePerformanceCounter() {
    double currentTime = glfwGetTime();
    m_nbFrames++;
    if (currentTime - m_lastTime >= 1.0) {
        std::string title = "NEA | " + std::to_string(1000.0 / m_nbFrames) + "ms | " + std::to_string(m_nbFrames) + " FPS";
        glfwSetWindowTitle(m_window, title.c_str());
        m_nbFrames = 0;
        m_lastTime += 1.0;
    }
}
