#include <random>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "../include/Application.h"
#include "../include/Primitives.h"
#include "../include/Collision.h"
#include "../include/States.h"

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
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(m_window);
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

    glEnable(GL_DEPTH_TEST);

    // ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;

    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;

    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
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
    m_AABBMesh = std::make_unique<Mesh>(m_cubeMesh->GetLocalAABB().getVertices(), m_cubeMesh->GetLocalAABB().indices);
    // m_sofaModel = std::make_unique<Model>("resources/sofa/uploads_files_2769712_Couch+William+302.obj");

    m_diffuseMap = std::make_unique<Texture>("resources/wall-7-granite-DIFFUSE.jpg");
    m_specularMap = std::make_unique<Texture>("resources/wall-7-granite-SPECULAR.jpg");

    m_objectShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/objectShader.fs");
    m_lightShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/lightShader.fs");

    std::random_device rd1;
    std::mt19937 gen1(rd1());
    std::uniform_real_distribution<> dis1(-1, 1);

    std::random_device rd2;
    std::mt19937 gen2(rd2());
    std::uniform_real_distribution<> dis2(0, 100);

    std::random_device rd3;
    std::mt19937 gen3(rd3());
    std::uniform_real_distribution<> dis3(-1.0, 1);

    const int cubeCount = 5;
    RigidBody* cubeBodies[cubeCount];
    for (int i = 0; i < cubeCount; i++) {
        cubeBodies[i] = m_physicsWorld.createBody();
        cubeBodies[i]->position = vec3{ (float)dis1(gen1), (float)dis2(gen2), (float)dis3(gen3) };
        cubeBodies[i]->collider = std::make_unique<Collider>();
        cubeBodies[i]->collider->localOBB = m_cubeMesh->GetLocalOBB();
        cubeBodies[i]->setMass(1.0f);
    }
    m_controlledBody = cubeBodies[0];

    // RigidBody* sofaBody = m_physicsWorld.createBody();
    // sofaBody->position = vec3{ -3.0f, 1.0f, -1.0f };
    // sofaBody->collider = std::make_unique<Collider>();
    // sofaBody->collider->localOBB = m_sofaModel->GetLocalOBB();

    vec3 floorScale{ 100.0f, 0.5f, 100.0f };
    OBB floorOBB = m_cubeMesh->GetLocalOBB();
    floorOBB.centre = floorOBB.centre * floorScale;
    floorOBB.extents = floorOBB.extents * floorScale;

    RigidBody* floorBody = m_physicsWorld.createBody();
    floorBody->position = vec3{ 0.0f, -1.25f, 0.0f };
    floorBody->collider = std::make_unique<Collider>();
    floorBody->collider->localOBB = floorOBB;
    floorBody->setMass(0.0f);

    // Light
    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_lightShader.get(),
        .transform = {
            .position = vec3{-1.0f, 2.5f, -2.0f},
            .orientation = quat::fromAxisAngle(vec3{0.2f, 1.0f, 0.3f}, radians(49.0f)),
            .scale    = vec3{0.5f, 0.5f, 0.5f},
        },
        .color = vec3{1.0f, 1.0f, 1.0f}
        });

    // Primitive Cube
    for (int i = 0; i < cubeCount; i++) {
        m_sceneObjects.push_back({
            .mesh = m_cubeMesh.get(),
            .model = nullptr,
            .diffuseMap = m_diffuseMap.get(),
            .specularMap = m_specularMap.get(),
            .shader = m_objectShader.get(),
            .body = cubeBodies[i],
            .color = vec3{1.0f, 0.5f, 0.31f}
            });
    }

    // Floor
    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .body = floorBody,
        .transform = {
            .scale = floorScale,
        },
        .color = vec3{1.0f, 1.0f, 1.0f}
        });

    // Sofa Model
    // m_sceneObjects.push_back({
    //     .mesh = nullptr,
    //     .model = m_sofaModel.get(),
    //     .diffuseMap = m_diffuseMap.get(),
    //     .specularMap = m_specularMap.get(),
    //     .shader = m_objectShader.get(),
    //     .body = sofaBody,
    //     .color = vec3{1.0f, 1.0f, 1.0f}
    //     });
}

void Application::run() {
    m_lastFrame = static_cast<float>(glfwGetTime());
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();

        // Start the ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // FPS calculation
        float currentFrame = static_cast<float>(glfwGetTime());
        m_deltaTime = currentFrame - m_lastFrame;
        m_lastFrame = currentFrame;

        handleInput(m_deltaTime);
        if (state == State::Play) updatePhysics(std::min(m_deltaTime, 1.0f / 30.0f));
        syncTransforms();

        drawUI();
        render();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        updatePerformanceCounter();

        glfwSwapBuffers(m_window);
    }
}

void Application::handleInput(float deltaTime) {
    m_input.updateCursorMode(m_window);
    m_input.handleKeyboard(m_window, deltaTime);

    if (m_controlledBody && !ImGui::GetIO().WantCaptureKeyboard) m_input.handleObjectForce(m_window, *m_controlledBody, m_objectForceMagnitude, m_objectTorqueMagnitude);
}

void Application::updatePhysics(float dt) {
    m_physicsWorld.step(dt);
}

void Application::syncTransforms() {
    for (auto& obj : m_sceneObjects)
        obj.syncFromBody();
}

void Application::render() {
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    mat4 view = mat4::lookAt(m_camera.position, m_camera.position + m_camera.front(), m_camera.up());

    int w, h;
    glfwGetFramebufferSize(m_window, &w, &h);
    mat4 projection = mat4::perspective((float)w / (float)h, radians(45.0f), 0.1f, 100.0f);

    vec3 lightPos = m_sceneObjects[0].transform.position;

    // Set shader uniforms
    m_objectShader->use();
    m_objectShader->setMat4("uView", view);
    m_objectShader->setMat4("uProjection", projection);
    m_objectShader->setVec3("uCameraPos", m_camera.position);
    m_objectShader->setVec3("uLight.position", lightPos);
    m_objectShader->setVec3("uLight.ambient", vec3{ 0.2f, 0.2f, 0.2f });
    m_objectShader->setVec3("uLight.diffuse", vec3{ 0.5f, 0.5f, 0.5f });
    m_objectShader->setVec3("uLight.specular", vec3{ 1.0f, 1.0f, 1.0f });
    m_objectShader->setFloat("uLight.constant", 1.0f);
    m_objectShader->setFloat("uLight.linear", 0.09f * 0.0f);
    m_objectShader->setFloat("uLight.quadratic", 0.032f * 0.0f);

    m_lightShader->use();
    m_lightShader->setMat4("uView", view);
    m_lightShader->setMat4("uProjection", projection);

    for (auto& obj : m_sceneObjects) {
        obj.shader->use();
        obj.shader->setMat4("uModel", obj.getModelMatrix());

        if (obj.shader == m_objectShader.get()) {
            if (obj.mesh) {
                obj.shader->setInt("uMaterial.diffuse", 0);
                obj.diffuseMap->bind(0);
                obj.shader->setInt("uMaterial.specular", 1);
                obj.specularMap->bind(1);
            }
            obj.shader->setFloat("uMaterial.shininess", 16.0f);
        }
        else if (obj.shader == m_lightShader.get()) {
            obj.shader->setVec3("uObjectColor", obj.color);
        }

        if (obj.model) obj.model->draw(obj.shader);
        else if (obj.mesh) obj.mesh->draw(obj.shader);
    }
    /*
    // Draw AABB's
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);

    m_lightShader->use();

    for (auto& obj : m_sceneObjects) {
        if (obj.body && obj.body->collider) {
            const OBB& obb = obj.body->worldOBB;
            const AABB& box = obj.body->worldAABB;

            // OBB
            mat4 obbModel = mat4::translate(obb.centre)
                          * mat4::rotate(obb.orientation)
                          * mat4::scale(obb.extents * 2.0f);
            m_lightShader->setMat4("uModel", obbModel);
            vec3 obbColour = obj.body->colliding ? vec3{ 1.0f, 0.0f, 0.0f } : vec3{ 1.0f, 1.0f, 0.0f };
            m_lightShader->setVec3("uObjectColor", obbColour);
            m_AABBMesh->draw(m_lightShader.get());

            // Broad-phase AABB
            mat4 aabbModel = mat4::translate((box.min + box.max) * 0.5f)
                           * mat4::scale(box.max - box.min);
            m_lightShader->setMat4("uModel", aabbModel);
            m_lightShader->setVec3("uObjectColor", vec3{ 0.0f, 1.0f, 0.0f });
            m_AABBMesh->draw(m_lightShader.get());
            continue;
        }

        const AABB* local = obj.mesh ? &obj.mesh->GetLocalAABB()
                          : obj.model ? &obj.model->GetLocalAABB()
                          : nullptr;
        if (!local) continue;

        AABB world = local->recalculateAABB(obj.getModelMatrix());
        mat4 model = mat4::translate((world.min + world.max) * 0.5f)
                   * mat4::scale(world.max - world.min);
        m_lightShader->setMat4("uModel", model);
        m_lightShader->setVec3("uObjectColor", vec3{ 0.0f, 0.5f, 0.0f });
        m_AABBMesh->draw(m_lightShader.get());
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    // Contact points
    glDisable(GL_DEPTH_TEST);
    for (const Contact& contact : m_physicsWorld.contacts()) {
        for (int i = 0; i < contact.pointCount; i++) {
            mat4 pointModel = mat4::translate(contact.points[i].pos)
                            * mat4::scale(vec3{ 0.05f, 0.05f, 0.05f });
            m_lightShader->setMat4("uModel", pointModel);
            m_lightShader->setVec3("uObjectColor", vec3{ 0.0f, 0.5f, 1.0f });
            m_AABBMesh->draw(m_lightShader.get());
        }
    }
    glEnable(GL_DEPTH_TEST);
    */
}

void Application::drawUI() {
    ImGui::ShowDemoWindow();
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
