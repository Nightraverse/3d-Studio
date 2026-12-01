/*
 * Workshop 1
 * Computer Graphics course
 * Dept of Computing Science, Umea University
 * Niclas Borlin, niclas.borlin@cs.umu.se
 *
 * Adapted from code by Stefan Johansson, stefanj@cs.umu.se
 */

#include <iostream>
#include "openglwindow.h"
#include "fileReader.h"


// Initialize OpenGL context and viewport.
OpenGLWindow::OpenGLWindow(const GlfwContext &x, std::string title, int width,
	int height, bool verbose)
{
    if (width <= 0 || height <= 0)
        throw std::invalid_argument("Window size must be positive");
    
    // Store verbosity for shutdown
    m_verbose = verbose;

    // Store the title for debugging purposes
    m_title = title;

    if (m_verbose)
	std::cout << "Creating a window with title \"" << m_title << "\"...";
    
    // Store window size and create window
    m_windowWidth = width;
    m_windowHeight = height;

    // Create a window with the requested size and title, in windowed
    // (non-fullscree) mode, without any sharing of resources
    m_window = glfwCreateWindow(width, height, m_title.c_str(), nullptr, nullptr);
    if (m_window == nullptr) {
	std::cerr << "GLFW: Failed to create a window." << std::endl;
	return;
    }
    

    
    if (m_verbose)
	std::cout << "done." << std::endl;

    // Have OpenGL calls affect this window's framebuffer
    glfwMakeContextCurrent(m_window);

 // Set the user pointer of this window, to be used by frameBufferSizeCallback
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, framebufferSizeCallback);
    glfwSetKeyCallback(m_window, keyCallBack);
    glfwSetCursorPosCallback(m_window, cursorPosCallback);
    // TROUBLESHOOTING:std::cout << ">>> Callback registered, window " << m_window << std::endl;

    // Set redraw speed to one refresh cycle (VSync)
    glfwSwapInterval(1); 

    // Init glad unless it has been loaded before
    static bool gladLoaded = false;
    if (!gladLoaded) {
	if (m_verbose)
	    std::cout << "Window \"" << m_title << "\": Setting up glad...";
	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
	    std::cerr << "Failed to init glad, exiting." << std::endl;
	    return;
	}
	if (m_verbose)
	    std::cout << "done." << std::endl;
	// Remember that glad has been loaded
	gladLoaded = true;
    } else {
	// Just do a printout if glad is already loaded
	if (m_verbose)
	    std::cout << "Window \"" << m_title
		 << "\": glad is already loaded, continuing." << std::endl;
    }


    // added as instructed from project part 2
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    
    // Enable Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    
    // Enable Gamepad Controls
    //io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    // Setup Dear ImGui style
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsClassic();
    
    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init(NULL);


    // Set initial viewport rectangle
    // Must be re-called on window resize
    glViewport(0,0, width, height);
}


void OpenGLWindow::keyCallBack(GLFWwindow* w, int key, int /*scancode*/, int action, int /*mods*/) {
	auto* self = static_cast<OpenGLWindow*>(glfwGetWindowUserPointer(w));
	if (self) { self -> onKey(key, action); }
}


void OpenGLWindow::cursorPosCallback(GLFWwindow* w, double x, double y) {
    auto* self = static_cast<OpenGLWindow*>(glfwGetWindowUserPointer(w));
    if (!self) return;

    double dx = x - self->m_lastX;
    double dy = y - self->m_lastY;
    self->m_lastX = x;  
    self->m_lastY = y;

    if (ImGui::GetIO().WantCaptureMouse) return;   // mouse is over the GUI
    bool active = glfwGetMouseButton(w, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS || glfwGetKey(w, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;
    if (active) self->onMouseDrag(dx, dy);
}


// Close the window if opened and shut down GLFW
OpenGLWindow::~OpenGLWindow()
{

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (m_verbose)
	std::cout << "Window \"" << m_title << "\": Closing GLFW window...";
    if (m_window) {
	glfwDestroyWindow(m_window);
	if (m_verbose)
	    std::cout << "done." << std::endl;
    } else {
	if (m_verbose)
	    std::cout << "window ptr was null, nothing to do." << std::endl;
    }
}

// Set the background color of the window with a specified alpha
void OpenGLWindow::setBackgroundColor(Vec4 c)
{
    if (m_verbose)
	std::cout << "Window \"" << m_title << "\": Setting background color to "
	     << c.toString(2) << "...";
    // Set the background color
    glClearColor(c.values[0], c.values[1], c.values[2], c.values[3]);
    if (m_verbose)
	std::cout << "done." << std::endl;
}

// Set the background color of the window with alpha = 1
void OpenGLWindow::setBackgroundColor(Vec3 c)
{
    setBackgroundColor(Vec4(c, 1.0f));
}

// Render the content of the window
void OpenGLWindow::display(void)
{
    // Clear the framebuffer using the current clear color
    glClear(GL_COLOR_BUFFER_BIT);

    // Present the back buffer to the front buffer
    glfwSwapBuffers(m_window);

    if (m_verbose)
	std::cout << "Window \"" << m_title << "\": display() called." << std::endl;
}

// Render the scene 
void OpenGLWindow::displayNow()
{
    if (glfwGetCurrentContext() == nullptr)
        return;

    display();
}

// Start the event loop
void OpenGLWindow::start(){

    //bool show_demo_window = false;
    // Loop until the user closes the window
    while (!glfwWindowShouldClose(m_window)) {
        // Start the Dear ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // ImGui example gui
        //ImGui::ShowDemoWindow(&show_demo_window);

        // Draw the gui
        DrawGui();
        
        makeCurrent(); // matters only with several windows
        display(); // virtual: calls GeometryRender::display()
        
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        
        glfwSwapBuffers(m_window);
        
        // Sleep until an event arrives
        glfwWaitEvents();
    }
}


// Function to be called when the window size is changed
void OpenGLWindow::framebufferSizeCallback(GLFWwindow* w, int width, int height){
	std::cout << ">>> Resize to " << width << "x" << height << std::endl;
	// Recover our object from the raw GLFW pointer
	auto* self = static_cast<OpenGLWindow*>(glfwGetWindowUserPointer(w));
	if (!self) return;
	
	// Must make the context current before the call to glViewPort
	self->makeCurrent();
	glViewport(0, 0, width, height);
	
	// Store the window size
	self->m_windowWidth = width;
	self->m_windowHeight = height;
	// Redraw immediately unless the window is minimized (size 0)
	if (width > 0 && height > 0) { self->displayNow(); }
}


void OpenGLWindow::DrawGui(){
    
    IM_ASSERT(ImGui::GetCurrentContext() != NULL && "Missing dear imgui context.");

    static ImGuiSliderFlags flags = ImGuiSliderFlags_AlwaysClamp;
    static ImGuiFileDialog fileDialog;

    ImGui::Begin("3D Studio");


    if (ImGui::CollapsingHeader("OBJ File")) {
        ImGui::Text("OBJ file: %s", objFileName.c_str());

        if (ImGui::Button("Open File"))
            fileDialog.OpenDialog("ChooseFileDlgKey", "Choose File", ".obj");

        if (fileDialog.Display("ChooseFileDlgKey")) {
            if (fileDialog.IsOk() == true) {
                objFileName = fileDialog.GetCurrentFileName();
                objFilePath = fileDialog.GetCurrentPath();
                std::cout << "OBJ file: " << objFileName << std::endl << "Path: " << objFilePath << std::endl;
                // changed from the original loadObj(objFileName) to match actual instance
                // onObjChosen(objFilePath + "/" + objFileName);
                loadFile(objFileName);
            }
        fileDialog.Close();
        }
    }


    if (ImGui::CollapsingHeader("Projection")) {
        const char* items[] = {"Perspective", "Parallel" };

        if (ImGui::Combo("projection", &projType, items, IM_ARRAYSIZE(items), IM_ARRAYSIZE(items)));

        if (projType == 0) {
            ImGui::SliderFloat("Field of view",&fov, 20.0f, 160.0f, "%1.0f", flags);
            ImGui::SliderFloat("Far",&farplane, 1.0f, 1000.0f, "%1.0f", flags);
        }

        if (projType == 1) {
            ImGui::SliderFloat("Top",&top, 1.0f, 100.0f, "%.1f", flags);
            ImGui::SliderFloat("Far",&farplane, 1.0f, 1000.0f, "%1.0f", flags);
            ImGui::SliderFloat("Oblique scale",&obliqueScale, 0.0f, 1.0f, "%.1f", flags);
            ImGui::SliderAngle("Oblique angle",&obliqueAngleRad, 15, 75, "%1.0f", flags);
        }

    }

    ImGui::End();
}