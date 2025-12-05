#ifdef _WIN32
#include <windows.h>
#endif

#include <GLFW/glfw3.h>
#include <iostream>

#include <sdk_api.h>
#include <cmn_type.h>
#include <lib_export.h>

int main() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "ERROR: Failed to initialize GLFW" << std::endl;
        return -1;
    }
    std::cout << "GLFW initialized successfully" << std::endl;
    
    // Print GLFW version
    int major, minor, revision;
    glfwGetVersion(&major, &minor, &revision);
    std::cout << "GLFW Version: " << major << "." << minor << "." << revision << std::endl;
    
    // Настройка OpenGL контекста
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
		// Для Windows: установить совместимость с DirectX
	#ifdef _WIN32
		glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
		glfwWindowHint(GLFW_CONTEXT_CREATION_API, GLFW_NATIVE_CONTEXT_API);
	#endif

    // Create a window
    GLFWwindow* window = glfwCreateWindow(800, 600, "GLFW Test - Press ESC to exit", nullptr, nullptr);
    if (!window) {
        std::cerr << "ERROR: Failed to create GLFW window" << std::endl;
        const char* description;
        int code = glfwGetError(&description);
        if (description) {
            std::cerr << "Error code: " << code << ", description: " << description << std::endl;
        }
        glfwTerminate();
        return -1;
    }
    std::cout << "GLFW window created successfully" << std::endl;
    
    // Make the window's context current
    glfwMakeContextCurrent(window);
    
    // Вывод информации о OpenGL
    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "OpenGL Vendor: " << glGetString(GL_VENDOR) << std::endl;
    std::cout << "OpenGL Renderer: " << glGetString(GL_RENDERER) << std::endl;
    
    // Включение vsync (опционально)
    glfwSwapInterval(1);
    
    // Set up key callback to close window on ESC
    glfwSetKeyCallback(window, [](GLFWwindow* window, int key, int scancode, int action, int mods) {
        if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
    });
    
    // Также можно закрывать по клику на крестик
    glfwSetWindowCloseCallback(window, [](GLFWwindow* window) {
        std::cout << "Window close requested" << std::endl;
    });
    
    // Обработка изменения размера окна
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow* window, int width, int height) {
        std::cout << "Framebuffer resized to: " << width << "x" << height << std::endl;
        glViewport(0, 0, width, height);
    });
    
    std::cout << "Window is ready. Press ESC or close window to exit." << std::endl;
    
    // Получаем начальные размеры окна
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    std::cout << "Initial framebuffer size: " << width << "x" << height << std::endl;
    
    // Устанавливаем начальный viewport
    glViewport(0, 0, width, height);
    
    // Main loop
    while (!glfwWindowShouldClose(window)) {
        // Очищаем цветовой буфер
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        
        // Здесь можно добавить отрисовку OpenGL
        
        // Обмениваем буферы
        glfwSwapBuffers(window);
        
        // Poll for and process events
        glfwPollEvents();
    }
    
    // Cleanup
    glfwDestroyWindow(window);
    glfwTerminate();
    std::cout << "GLFW terminated successfully" << std::endl;
    return 0;
}