#pragma once
#include <GLFW/glfw3.h>
#include "Camera.h"
#include "RigidBody.h"

class InputHandler {
public:
    Camera& camera;
    float lastX = 400.0f, lastY = 300.0f;
    bool firstMouse = true;

    InputHandler(Camera& cam) : camera(cam) {}

    void handleMouse(float xpos, float ypos) {
        if (firstMouse) {
            lastX = xpos;
            lastY = ypos;
            firstMouse = false;
        }

        float xoffset = xpos - lastX;
        float yoffset = lastY - ypos;
        lastX = xpos;
        lastY = ypos;

        xoffset *= camera.sensitivity;
        yoffset *= camera.sensitivity;

        camera.rotateYaw(-xoffset);
        camera.rotatePitch(yoffset);
    }

    void handleKeyboard(GLFWwindow* window, float dt) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        float velocity = camera.speed * dt;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            camera.position += camera.front() * velocity;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            camera.position -= camera.front() * velocity;
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            camera.position -= camera.right() * velocity;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            camera.position += camera.right() * velocity;
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
            camera.rotateRoll(-camera.rollSpeed * dt);
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
            camera.rotateRoll(camera.rollSpeed * dt);
    }

    void handleObjectForce(GLFWwindow* window, RigidBody& body, float forceMagnitude) const {
        vec3 inputDir{};

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)            inputDir.z -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)          inputDir.z += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)          inputDir.x -= 1.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)         inputDir.x += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS)   inputDir.y += 1.0f;
        if (glfwGetKey(window, GLFW_KEY_RIGHT_CONTROL) == GLFW_PRESS) inputDir.y -= 1.0f;

        if (inputDir.length() > 0.0f)
            body.applyForce(inputDir.normalise() * forceMagnitude);
    }
};