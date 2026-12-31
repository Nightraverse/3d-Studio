/*
 * openglwindow.h
 *
 * Workshop 1
 * Computer Graphics course
 * Dept of Computing Science, Umea University
 * Niclas Borlin, niclas.borlin@cs.umu.se
 *
 * Adapted from code by Stefan Johansson, stefanj@cs.umu.se
 */

#pragma once

#include "glfwcontext.h"
#include "3dstudio.h"
#include "imgui.h"
#include "ImGuiFileDialog.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

// added as instructed for project part 2
const float pi_f = 3.1415926f;

// Define a class to handle the initialization of an OpenGL window.
//
// All geometry-specific calls are handled by the subclass
// GeometryRender.

class OpenGLWindow {
public:
    // Create a window using GLFW with the given title and size
    // The GlfwContext enforces that GLFW has been initialized
    OpenGLWindow(const GlfwContext &,std::string title, int width, int height,
	bool verbose = false);
    // Cleanup
    virtual ~OpenGLWindow();

    // Disallow copy constructors
    OpenGLWindow(const OpenGLWindow&) = delete;
    OpenGLWindow& operator=(const OpenGLWindow&) = delete;
    
    // Set the background color of the window
    // The color contains r,g,b,a
    void setBackgroundColor(Vec4 c);
    // Set the background color with a=1
    void setBackgroundColor(Vec3 c);

    // Make the OpenGL context of this window current
    void makeCurrent() const { glfwMakeContextCurrent(m_window); }

    // Display the content of the window. Overridden in the
    // GeometryRender subclass.
    virtual void display();

    // Force a display call
    void displayNow(void);

    // Start the event loop
    void start(void);

    std::string getTitle(void) const { return m_title; }

    void DrawGui();
    std::string objFileName;
    std::string objFilePath;

    float fov = 60.0f;
    float farplane = 500.0f;
    float top = 1.0f;
    float obliqueScale = 0.0f;
    float obliqueAngleRad = pi_f/4.0f;
    int projType = 0;
    float Ia[3] = {0.1f, 0.1f, 0.1f};
    float Il[3] = {0.4f, 0.4f, 0.2f};
    float ka[3] = {1.0f, 1.0f, 1.0f}, kd[3] = {1.0f, 1.0f, 1.0f}, ks[3] = {1.0f, 1.0f, 1.0f};
    float lightPos[3] = {1.0f, 1.0f, 2.0f};
    float alpha = 15.0f;
    bool useTexture = true;

    virtual void loadFile(const std::string& path) {}
protected:
    // For debugging
    bool m_verbose = false;
    std::string m_title;
    
    // for rotation with mouse buttons
    virtual void onKey(int key, int action){}
    
    // moved from private to easily access from geometryrender
    int m_windowWidth = 0;
    int m_windowHeight = 0;

    // for mouse handling
    virtual void onMouseDrag(double dx, double dy) {}
    
private:
    static void framebufferSizeCallback(GLFWwindow* w, int width, int height);	
    	
    // Store the window pointer and size
    GLFWwindow* m_window = nullptr;
    
    
    // for rotation with mouse buttons
    static void keyCallBack(GLFWwindow* w, int key, int scancode, int action, int mods);

    // for mouse event handling
    static void cursorPosCallback(GLFWwindow* w, double x, double y);
    double m_lastX = 0; 
    double m_lastY = 0;
    
};

