#include "../include/Application.h"
#include "../include/Primitives.h"
#include "../include/Collision.h"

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
    m_AABBMesh = std::make_unique<Mesh>(m_cubeMesh->GetLocalAABB().getVertices(), m_cubeMesh->GetLocalAABB().indices);
    // m_sofaModel = std::make_unique<Model>("resources/sofa/uploads_files_2769712_Couch+William+302.obj");

    m_diffuseMap = std::make_unique<Texture>("resources/wall-7-granite-DIFFUSE.jpg");
    m_specularMap = std::make_unique<Texture>("resources/wall-7-granite-SPECULAR.jpg");

    m_objectShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/objectShader.fs");
    m_lightShader = std::make_unique<Shader>("shaders/shader.vs", "shaders/lightShader.fs");

    RigidBody* cubeBody = m_physicsWorld.createBody();
    cubeBody->position = vec3{ 0.0f, 0.0f, 0.0f };
    cubeBody->collider = std::make_unique<Collider>();
    cubeBody->collider->localOBB = m_cubeMesh->GetLocalOBB();
    cubeBody->setMass(1.0f);
    m_controlledBody = cubeBody;

    RigidBody* cubeBody2 = m_physicsWorld.createBody();
    cubeBody2->position = vec3{ 1.0f, 0.0f, -1.0f };
    cubeBody2->collider = std::make_unique<Collider>();
    cubeBody2->collider->localOBB = m_cubeMesh->GetLocalOBB();
    cubeBody2->setMass(2.0f);

    RigidBody* cubeBody3 = m_physicsWorld.createBody();
    cubeBody3->position = vec3{ 1.1f, 2.0f, -1.2f };
    cubeBody3->collider = std::make_unique<Collider>();
    cubeBody3->collider->localOBB = m_cubeMesh->GetLocalOBB();
    cubeBody3->setMass(2.0f);

    // RigidBody* sofaBody = m_physicsWorld.createBody();
    // sofaBody->position = vec3{ -3.0f, 1.0f, -1.0f };
    // sofaBody->collider = std::make_unique<Collider>();
    // sofaBody->collider->localOBB = m_sofaModel->GetLocalOBB();

    vec3 floorScale{ 10.0f, 0.5f, 10.0f };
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
    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .body = cubeBody,
        .color = vec3{1.0f, 0.5f, 0.31f}
        });

    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .body = cubeBody2,
        .color = vec3{1.0f, 0.5f, 0.31f}
        });

    m_sceneObjects.push_back({
        .mesh = m_cubeMesh.get(),
        .model = nullptr,
        .diffuseMap = m_diffuseMap.get(),
        .specularMap = m_specularMap.get(),
        .shader = m_objectShader.get(),
        .body = cubeBody3,
        .color = vec3{1.0f, 0.5f, 0.31f}
        });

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
        float currentFrame = static_cast<float>(glfwGetTime());
        m_deltaTime = currentFrame - m_lastFrame;
        m_lastFrame = currentFrame;

        handleInput(m_deltaTime);
        updatePhysics(std::min(m_deltaTime, 1.0f / 30.0f));
        syncTransforms();

        render();
        updatePerformanceCounter();

        glfwSwapBuffers(m_window);
        glfwPollEvents();
    }
}

void Application::handleInput(float deltaTime) {
    m_input.handleKeyboard(m_window, deltaTime);

    if (m_controlledBody) m_input.handleObjectForce(m_window, *m_controlledBody, m_objectForceMagnitude, m_objectTorqueMagnitude);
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
    m_objectShader->setFloat("uLight.linear", 0.09f);
    m_objectShader->setFloat("uLight.quadratic", 0.032f);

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
