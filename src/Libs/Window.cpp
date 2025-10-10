#include "Window.h"

Window::Window()
{
    width = 800;
    height = 600;
    glfwMajorVersion = 3;
    glfwMinorVersion = 1;
}

Window::Window(GLint windowWidth, GLint windowHeight, GLint majorVersion, GLint minorVersion)
{
    width = windowWidth;
    height = windowHeight;
    glfwMajorVersion = majorVersion;
    glfwMinorVersion = minorVersion;
}

Window::~Window()
{
    glfwDestroyWindow(mainWindow);
    glfwTerminate();
}

int Window::initialise()
{
    // === Init GLFW ===
    if (!glfwInit())
    {
        printf("GLFW initialisation failed!\n");
        glfwTerminate();
        return 1;
    }

    // === Setup GLFW window properties ===
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, glfwMajorVersion);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, glfwMinorVersion);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    mainWindow = glfwCreateWindow(width, height, "Test Window", NULL, NULL);
    if (!mainWindow)
    {
        printf("GLFW window creation failed!\n");
        glfwTerminate();
        return 1;
    }

    // Center window on screen
    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(primary);
    if (primary && mode)
    {
        int screenWidth = mode->width;
        int screenHeight = mode->height;
        glfwSetWindowPos(mainWindow,
                         (screenWidth - width) / 2,
                         (screenHeight - height) / 2);
    }

    // === Get Buffer size info ===
    glfwGetFramebufferSize(mainWindow, &bufferWidth, &bufferHeight);

    // === Make OpenGL context current ===
    glfwMakeContextCurrent(mainWindow);

    // === Enable modern extensions ===
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        printf("GLEW initialisation failed!\n");
        glfwDestroyWindow(mainWindow);
        glfwTerminate();
        return 1;
    }

    // === Enable depth test ===
    glEnable(GL_DEPTH_TEST);

    // === Set viewport ===
    glViewport(0, 0, bufferWidth, bufferHeight);

    return 0;
}
