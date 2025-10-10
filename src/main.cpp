#undef GLFW_DLL
#include <iostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Libs/Window.h"
#include "Libs/Mesh.h"
#include "Libs/Shader.h"
#include "Libs/stb_image.h"

const GLint WIDTH = 800, HEIGHT = 600;

Window mainWindow;
Mesh *adultMesh;
Mesh *kidMesh;
Mesh *bossMesh;
Mesh *moneyMesh;
Mesh *doraemonMesh;
Shader *mainShader;

float yaw = -90.0f, pitch = 0.0f;
glm::vec3 cameraPos(0.0f, 0.6f, 2.0f);
glm::vec3 cameraDir(0.0f, -0.2f, -1.0f);
glm::vec3 upVec(0.0f, 1.0f, 0.0f);

unsigned int texAdult, texKid, texBoss, texMoney, texDoraemon;

// === Mouse look ===
void checkMouse()
{
    double mouseX, mouseY;
    glfwGetCursorPos(mainWindow.getWindow(), &mouseX, &mouseY);
    static double lastX = mouseX, lastY = mouseY;
    float xOffset = static_cast<float>(mouseX - lastX);
    float yOffset = static_cast<float>(lastY - mouseY);
    lastX = mouseX;
    lastY = mouseY;

    float sensitivity = 0.1f;
    xOffset *= sensitivity;
    yOffset *= sensitivity;
    yaw += xOffset;
    pitch += yOffset;
    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;
}

// === Texture Loader ===
unsigned int LoadTexture(const char *path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char *data = stbi_load(path, &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = nrChannels == 1 ? GL_RED : (nrChannels == 3 ? GL_RGB : GL_RGBA);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    else
    {
        std::cout << "Failed to load texture: " << path << std::endl;
    }
    stbi_image_free(data);
    return textureID;
}

// === Setup Scene ===
void SetupScene()
{
    mainWindow = Window(WIDTH, HEIGHT, 3, 3);
    mainWindow.initialise();

    adultMesh = new Mesh();
    adultMesh->CreateMeshFromOBJ("Models/adult.obj");

    kidMesh = new Mesh();
    kidMesh->CreateMeshFromOBJ("Models/kid.obj");

    bossMesh = new Mesh();
    bossMesh->CreateMeshFromOBJ("Models/boss.obj");

    moneyMesh = new Mesh();
    moneyMesh->CreateMeshFromOBJ("Models/money.obj");

    doraemonMesh = new Mesh();
    doraemonMesh->CreateMeshFromOBJ("Models/doraemon.obj");

    texAdult = LoadTexture("Textures/adult_shaded.png");
    texKid = LoadTexture("Textures/kid_shaded.png");
    texBoss = LoadTexture("Textures/boss_shaded.png");
    texMoney = LoadTexture("Textures/money_shaded.png");
    texDoraemon = LoadTexture("Textures/doraemon_shaded.png");

    mainShader = new Shader();
    mainShader->CreateFromFiles("Shaders/shader.vert", "Shaders/shader.frag");
}

// === Main Loop ===
int main()
{
    SetupScene();

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)WIDTH / (float)HEIGHT,
        0.1f, 100.0f);

    float deltaTime = 0.0f, lastTime = 0.0f;

    while (!mainWindow.getShouldClose())
    {
        float currentTime = static_cast<float>(glfwGetTime());
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        glfwPollEvents();
        checkMouse();

        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        cameraDir = glm::normalize(direction);
        glm::vec3 cameraRight = glm::normalize(glm::cross(cameraDir, upVec));

        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_W) == GLFW_PRESS)
            cameraPos += cameraDir * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_S) == GLFW_PRESS)
            cameraPos -= cameraDir * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_A) == GLFW_PRESS)
            cameraPos -= cameraRight * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_D) == GLFW_PRESS)
            cameraPos += cameraRight * 3.0f * deltaTime;

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraDir, upVec);

        // Background color
        float time = glfwGetTime();
        float fogR = 0.95f + 0.02f * sin(time * 0.2f);
        float fogG = 0.96f + 0.02f * cos(time * 0.15f);
        float fogB = 0.98f;
        glClearColor(fogR, fogG, fogB, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        mainShader->UseShader();

        GLuint modelLoc = mainShader->GetUniformLocation("model");
        GLuint viewLoc = mainShader->GetUniformLocation("view");
        GLuint projLoc = mainShader->GetUniformLocation("projection");

        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));

        // === Light follows camera ===
        glm::vec3 lightPos = cameraPos;
        glm::vec3 lightDir = glm::normalize(cameraDir);
        glm::vec3 lightColor(1.0f, 0.95f, 0.85f);

        glUniform3fv(mainShader->GetUniformLocation("lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(mainShader->GetUniformLocation("lightDir"), 1, glm::value_ptr(lightDir));
        glUniform3fv(mainShader->GetUniformLocation("viewPos"), 1, glm::value_ptr(cameraPos));
        glUniform3fv(mainShader->GetUniformLocation("lightColour"), 1, glm::value_ptr(lightColor));

        // === Adult ===
        glm::mat4 modelAdult(1.0f);
        modelAdult = glm::translate(modelAdult, glm::vec3(0.8f, -0.5f, -3.0f));
        modelAdult = glm::rotate(modelAdult, glm::radians(-90.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelAdult));
        glBindTexture(GL_TEXTURE_2D, texAdult);
        adultMesh->RenderMesh();

        // === Boss ===
        glm::mat4 modelBoss(1.0f);
        modelBoss = glm::translate(modelBoss, glm::vec3(1.8f, -0.5f, -2.0f));
        modelBoss = glm::rotate(modelBoss, glm::radians(-90.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBoss));
        glBindTexture(GL_TEXTURE_2D, texBoss);
        bossMesh->RenderMesh();

        // === Money ===
        glm::mat4 modelMoney(1.0f);
        modelMoney = glm::translate(modelMoney, glm::vec3(1.5f, -0.5f, -4.0f));
        modelMoney = glm::rotate(modelMoney, glm::radians(-90.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMoney));
        glBindTexture(GL_TEXTURE_2D, texMoney);
        moneyMesh->RenderMesh();

        // === Kid ===
        glm::mat4 modelKid(1.0f);
        modelKid = glm::translate(modelKid, glm::vec3(-0.8f, -0.5f, -3.0f));
        modelKid = glm::rotate(modelKid, glm::radians(90.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelKid));
        glBindTexture(GL_TEXTURE_2D, texKid);
        kidMesh->RenderMesh();

        // === Doraemon ===
        glm::mat4 modelDoraemon(1.0f);
        modelDoraemon = glm::translate(modelDoraemon, glm::vec3(-1.5f, -0.5f, -4.0f));
        modelDoraemon = glm::rotate(modelDoraemon, glm::radians(90.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelDoraemon));
        glBindTexture(GL_TEXTURE_2D, texDoraemon);
        doraemonMesh->RenderMesh();

        glUseProgram(0);
        mainWindow.swapBuffers();
    }

    return 0;
}
