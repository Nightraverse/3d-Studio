/*
 * geometryrender.h
 *
 * Workshop 1
 * Computer Graphics course
 * Dept of Computing Science, Umea University
 * Niclas Borlin, niclas.borlin@cs.umu.se
 *
 * Adapted from code by Stefan Johansson, stefanj@cs.umu.se
 */
#pragma once

#include <vector>
#include <memory>
#include <filesystem>
#include "openglwindow.h"
#include "shaderprogram.h"

class GeometryRender : public OpenGLWindow {
public:
GeometryRender(const GlfwContext &ctx, std::filesystem::path shaderDir,
	std::string title, int width, int height, bool verbose = false);    
    ~GeometryRender() override;
    
    void initialize();
    virtual void display() override;
    void loadFile(const std::string& path) override;
    void moveCamera(float dx, float dy, float dz);

    GLuint m_texture = 0;
    void loadTexture(const std::string& filename);
    
private:
    // Created in initialize(); null until then
    std::unique_ptr<ShaderProgram> m_shader;
    std::filesystem::path m_shaderDir;    
    
    // for keybind rotations
    void onKey(int key, int action) override;

    // OpenGL buffers
    // handles to 
    GLuint m_vao = 0;
    GLuint m_vBuffer = 0;
    GLuint m_iBuffer = 0;

    // Geometry data
    std::vector<float> m_vertices; // ORIGINALLY: std::vector<Vec2> m_vertices;	
    std::vector<unsigned int> m_indices;
    std::vector<float> m_normals;

    bool loadGeometry(const std::string& filename);
    
    // defining the m_modelMat
    Mat4x4 m_modelMat = {
    	1.0, 0.0, 0.0, 0.0, 
    	0.0, 1.0, 0.0, 0.0,
    	0.0, 0.0, 1.0, 0.0,
    	0.0, 0.0, 0.0, 1.0
    };

    // camera for part 2
    float m_p0[3] = {0.0f, 0.0f, 2.0f};
    float m_pref[3] = {0.0f, 0.0f, 0.0f};
    float m_vup[3] = {0.0f, 1.0f, 0.0f};
    Mat4x4 m_viewMat;

    // helps mouse tracking
    void onMouseDrag(double dx, double dy) override;
    void cameraAxes(float x[3], float y[3], float z[3]) const;
};
