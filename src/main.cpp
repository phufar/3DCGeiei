/**
 * @file main.cpp
 * @brief Minimal OpenGL scene loader that renders five textured OBJ meshes with a camera you can move using WASD and mouse-look.
 *
 * @details
 *  - Frameworks: GLEW, GLFW, GLM, stb_image
 *  - Custom helpers: Window, Mesh, Shader (from ./Libs)
 *  - Assets expected under ./Models and ./Textures
 *
 * @section controls Controls
 *  - Mouse: look around (yaw/pitch), sensitivity = 0.1
 *  - W/A/S/D: move forward/left/back/right (speed = 3.0 units/sec)
 *  - ESC / window close: exit loop
 *
 * @section build Build & Run (example)
 *  - Linux/macOS (CMake suggested): link against GLEW, GLFW, OpenGL
 *  - Make sure working directory contains the Shaders/, Models/, Textures/ folders
 *
 * @note Light source is attached to the camera (flashlight-style).
 * @warning This example assumes valid, triangulated OBJ files and available textures.
 */ 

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

/**
 * @brief Default framebuffer size.
 */
const GLint WIDTH = 800, HEIGHT = 600;

/**
 * @brief Main window wrapper that initializes GLFW/GLEW and owns the GLFWwindow*.
 */
Window mainWindow;

/**
 * @name Scene Meshes
 * @brief Each pointer owns a loaded OBJ mesh for a character/prop.
 * @details They are allocated in @ref SetupScene and rendered every frame.
 * @{
 */
Mesh *adultMesh;
Mesh *kidMesh;
Mesh *bossMesh;
Mesh *moneyMesh;
Mesh *doraemonMesh;
/** @} */

/**
 * @brief Primary shader program used for all meshes.
 */
Shader *mainShader;

/**
 * @brief Euler angles for camera orientation in degrees.
 * @details Initialized to yaw=-90 so that the camera initially faces -Z.
 */
float yaw = -90.0f, pitch = 0.0f;

/**
 * @brief Poll current cursor position and update camera yaw/pitch with clamping.
 * @details Uses a static lastX/lastY to compute deltas, applies sensitivity scaling,
 *          then clamps pitch to [-89°, +89°] to avoid gimbal lock / upside-down flips.
 */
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

/**
 * @brief Load a 2D texture from disk with stb_image and create a GL texture object.
 * @param path Filesystem path to the image (supports RGB/RGBA & grayscale).
 * @return GLuint texture ID bound to GL_TEXTURE_2D with mipmaps generated.
 * @post The returned texture is complete and ready to glBindTexture(GL_TEXTURE_2D, id).
 * @note Uses glPixelStorei(GL_UNPACK_ALIGNMENT,1) to be robust to byte alignment.
 */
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

/**
 * @brief Initialize window/context, load meshes, textures, and compile/link shader.
 * @throws std::runtime_error (indirectly) if window or GL init fails inside helpers.
 * @post Global pointers (meshes/shader) and texture IDs are ready for rendering.
 */
unsigned int texAdult, texKid, texBoss, texMoney, texDoraemon;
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

/**
 * @brief Camera state.
 * @var cameraPos World-space camera position.
 * @var cameraDir Unit direction vector derived from yaw/pitch.
 * @var upVec     World up reference (0,1,0).
 */
glm::vec3 cameraPos(0.42f, 0.7f, 1.13f);
glm::vec3 cameraDir(0.0f, 0.0f, -1.0f);
glm::vec3 upVec(0.0f, 1.0f, 0.0f);
/**
 * @brief Program entry point. Sets up the scene and runs the render loop.
 * @return Exit status code (0 on normal exit).
 */
int main()
{
    /* =========================================================================================
     * Runtime flow (main loop overview)
     *  1) SetupScene(): create window/GL context, compile shaders, load meshes & textures.
     *  2) while (!shouldClose):
     *      2.1) Compute deltaTime for smooth movement independent of FPS.
     *      2.2) Poll input events and update camera angles from mouse.
     *      2.3) Recompute camera direction vectors from yaw/pitch.
     *      2.4) Apply WASD movement using cameraDir/cameraRight and deltaTime.
     *      2.5) Clear screen with a soft animated background color.
     *      2.6) Bind shader, set common uniforms (view/projection/light/viewPos).
     *      2.7) For each mesh: bind its texture, set model matrix, and draw.
     *      2.8) Swap buffers.
     *  3) Return 0
     * ========================================================================================= */
    // 1) One-time initialization: window/GL, shader build, asset loading
    SetupScene();

    // --- Camera matrices (view & projection) shared by all draws this frame ---    
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)WIDTH / (float)HEIGHT,
        0.1f, 100.0f);

    float deltaTime = 0.0f, lastTime = 0.0f;

    // === Main render loop ===
    while (!mainWindow.getShouldClose())
    {
        float currentTime = static_cast<float>(glfwGetTime());
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        glfwPollEvents();                // Process OS/window/input events
        checkMouse();                    // Update yaw/pitch from mouse movement

        // Recompute camera direction from yaw/pitch each frame
        glm::vec3 direction;
        direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        direction.y = sin(glm::radians(pitch));
        direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        cameraDir = glm::normalize(direction);
        glm::vec3 cameraRight = glm::normalize(glm::cross(cameraDir, upVec)); // Right vector for strafing

        // Keyboard movement (WASD) scaled by deltaTime
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_W) == GLFW_PRESS)
            cameraPos += cameraDir * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_S) == GLFW_PRESS)
            cameraPos -= cameraDir * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_A) == GLFW_PRESS)
            cameraPos -= cameraRight * 3.0f * deltaTime;
        if (glfwGetKey(mainWindow.getWindow(), GLFW_KEY_D) == GLFW_PRESS)
            cameraPos += cameraRight * 3.0f * deltaTime;

        // Debug: print camera state (can be noisy; consider toggling)
        std::cout << "Camera Position: (" << cameraPos.x << ", " << cameraPos.y << ", " << cameraPos.z << ")\n";
        std::cout << "Camera Direction: (" << cameraDir.x << ", " << cameraDir.y << ", " << cameraDir.z << ")\n";
        
        // Build LookAt view matrix from cameraPos, target (cameraPos + cameraDir), and world up
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraDir, upVec);

        // Background color: soft animated fog/sky to avoid harsh flat color
        float time = glfwGetTime();
        float fogR = 0.95f + 0.02f * sin(time * 0.2f);
        float fogG = 0.96f + 0.02f * cos(time * 0.15f);
        float fogB = 0.98f;
        glClearColor(fogR, fogG, fogB, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        mainShader->UseShader();         // Bind program for all subsequent draw calls

        // Cache uniform locations
        GLuint modelLoc = mainShader->GetUniformLocation("model");
        GLuint viewLoc = mainShader->GetUniformLocation("view");
        GLuint projLoc = mainShader->GetUniformLocation("projection");

        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));   // View matrix
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection)); // Projection matrix

        // --- Lighting parameters: follow the camera like a head-mounted lamp ---
        // === Light follows camera (flashlight) ===
        glm::vec3 lightPos = cameraPos;
        glm::vec3 lightDir = glm::normalize(cameraDir);
        glm::vec3 lightColor(1.0f, 0.95f, 0.85f);

        glUniform3fv(mainShader->GetUniformLocation("lightPos"), 1, glm::value_ptr(lightPos)); // world-space light position
        glUniform3fv(mainShader->GetUniformLocation("lightDir"), 1, glm::value_ptr(lightDir)); // for spot/dir lighting models
        glUniform3fv(mainShader->GetUniformLocation("viewPos"), 1, glm::value_ptr(cameraPos)); // used by specular term
        glUniform3fv(mainShader->GetUniformLocation("lightColour"), 1, glm::value_ptr(lightColor)); // warm-tinted light
        
        glm::vec3 AdultPos = glm::vec3(0.8f, -0.5f, -3.0f);
        glm::vec3 BossPos = glm::vec3(1.8f, -0.5f, -3.0f);
        glm::vec3 MoneyPos = glm::vec3(1.5f, -0.5f, -4.0f);
        glm::vec3 KidPos = glm::vec3(-0.8f, -0.5f, -3.0f);
        glm::vec3 DoraemonPos = glm::vec3(-1.3f, -0.5f, -3.9f);

        // ===Adult Mesh===
        glm::mat4 modelAdult(1.0f);
        modelAdult = glm::translate(modelAdult, AdultPos);
        modelAdult = glm::rotate(modelAdult, glm::radians(278.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelAdult));
        glBindTexture(GL_TEXTURE_2D, texAdult);
        adultMesh->RenderMesh();

        // ===Boss Mesh===
        glm::mat4 modelBoss(1.0f);
        modelBoss = glm::translate(modelBoss, BossPos);
        modelBoss = glm::rotate(modelBoss, glm::radians(300.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBoss));
        glBindTexture(GL_TEXTURE_2D, texBoss);
        bossMesh->RenderMesh();

        // ===Money Mesh===
        glm::mat4 modelMoney(1.0f);
        modelMoney = glm::translate(modelMoney, MoneyPos);
        modelMoney = glm::rotate(modelMoney, glm::radians(278.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMoney));
        glBindTexture(GL_TEXTURE_2D, texMoney);
        moneyMesh->RenderMesh();

        // ===Kid Mesh===
        glm::mat4 modelKid(1.0f);
        modelKid = glm::translate(modelKid, KidPos);
        modelKid = glm::rotate(modelKid, glm::radians(75.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelKid));
        glBindTexture(GL_TEXTURE_2D, texKid);
        kidMesh->RenderMesh();

        // ===Doraemon Mesh===
        glm::mat4 modelDoraemon(1.0f);
        modelDoraemon = glm::translate(modelDoraemon, DoraemonPos);
        modelDoraemon = glm::rotate(modelDoraemon, glm::radians(45.0f), glm::vec3(0, 1, 0));
        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelDoraemon));
        glBindTexture(GL_TEXTURE_2D, texDoraemon);
        doraemonMesh->RenderMesh();

        glUseProgram(0);              // Unbind program to be explicit
        mainWindow.swapBuffers();     // Present back buffer
    }

    return 0;
}
