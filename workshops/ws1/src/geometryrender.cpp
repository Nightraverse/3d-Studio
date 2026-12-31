/*
 *  Workshop 1
 *  Computer Graphics course
 *  Dept Computing Science, Umea University
 *  Stefan Johansson, stefanj@cs.umu.se
 */
 
 
 // to access the faceVertex and Model struct
#include "fileReader.h"
#include <stdexcept>
#include "geometryrender.h"
#include <cmath>
#include "matrix.h"
#include <iostream>
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"


// used for moveCamera function, both taken from matrix functions
static void normalize3(float v[3]){
    float len = std::sqrt(v[0]*v[0] + v[1]*v[1] + v[2]*v[2]);
    if (len == 0.0f) return;
    v[0] /= len; 
    v[1] /= len; 
    v[2] /= len;
}

static void cross3(const float a[3], const float b[3], float out[3]){
    out[0] = a[1]*b[2] - a[2]*b[1];
    out[1] = a[2]*b[0] - a[0]*b[2];
    out[2] = a[0]*b[1] - a[1]*b[0];
}


// Store shaderDir and call parent constructor with the rest
GeometryRender::GeometryRender(const GlfwContext &ctx, std::filesystem::path shaderDir, 
                            std::string title, int width, int height, bool verbose) : 
                            OpenGLWindow(ctx, std::move(title), width, height, verbose), 
                            m_shaderDir(std::move(shaderDir)){}

// destructor, deletes the buffers and vao
GeometryRender::~GeometryRender(){
    makeCurrent();                       // delete in the right context
    glDeleteVertexArrays(1, &m_vao);       // deleting 0 is silently ignored
    glDeleteBuffers(1, &m_vBuffer);
    glDeleteBuffers(1, &m_iBuffer);
    glDeleteTextures(1, &m_texture);
}

// Initialize OpenGL
void GeometryRender::initialize()
{
    makeCurrent();
    
    // Enable depth test. Needed for 3D data only.
    glEnable(GL_DEPTH_TEST);

    // Create a new ShaderProgram and store it in the shader member.
    // Destroys any old ShaderProgram object.
    m_shader.reset(new ShaderProgram(*this, m_shaderDir, "vshader.glsl", "fshader.glsl", m_verbose));

    // Load the source code for the shaders. Will throw an exception
    // if either file does not exist.
    m_shader->loadSources();
    // Compile and link the shaders. Will throw an exception for failure.
    m_shader->compileShaders();

    // initialises the viewing angle 
    view(m_viewMat, m_p0, m_pref, m_vup);

    // Load the vertex data
    if (!loadGeometry("cube.obj")) {
        throw std::runtime_error("Could not load cube.obj");
    }

    // CHANGE FOR GIVEN FILE NAME WHEN GIVEN UI
    loadTexture("bricks.bmp");
}

bool GeometryRender::loadGeometry(const std::string& filename){

	// REMOVED THE HARDCODED ASSIGNMENTS FOR m_vertices AND m_indices
	Model model;
	if(loadObj(filename, model) != 0 || model.vertices.empty() || model.triangles.empty()){
        return false;
	}
	
    // Prepares new indexes before replacing old ones
    std::vector<unsigned int> indices;
    indices.reserve(model.triangles.size());
    for (const auto& corner : model.triangles) {
        if (corner.v < 0 ||
            static_cast<std::size_t>(corner.v) >= model.vertices.size() / 3) {
            return false;
        }
        indices.push_back(static_cast<unsigned int>(corner.v));
    }

    // replaces the old indexes
    makeCurrent();
    glDeleteVertexArrays(1, &m_vao);
    glDeleteBuffers(1, &m_vBuffer);
    glDeleteBuffers(1, &m_iBuffer);
    


    m_vertices = model.vertices;
    m_indices = indices;

    // Create OpenGL buffer objects. Each object is initialized into
    // an empty, valid state with no GPU memory connected.
    // Each object is known via an object handle (an integer).

    // m_vBuffer will be used as a VBO (Vertex Buffer Object) and
    // store the vertex data.
    glCreateBuffers(1, &m_vBuffer);
    // m_iBuffer will be used as an EBO (Element Buffer Object) and
    // store indices into the VBO.
    glCreateBuffers(1, &m_iBuffer);
    
    // Allocate storage to the VBO and EBO in the GPU driver and copy
    // data from the CPU. The driver is responsible for how and when
    // to transfer the data to the GPU. Flags 0 means the content can
    // never be modified from the CPU.
    //
    // Since the data is copied to the driver, vertices and indices
    // may be freed after these calls.
    // CHANGED DATA TYPE FROM VEC2 TO FLOAT
 
    
    m_normals.assign(m_vertices.size(), 0.0f);
    for(size_t t = 0; t < m_indices.size(); t += 3){
        unsigned int i0 = m_indices[t];
        unsigned int i1 = m_indices[t + 1];
        unsigned int i2 = m_indices[t + 2];

        float e1[3], e2[3], n[3];
        for (int k = 0; k < 3; k++){
            e1[k] = m_vertices[3 * i1 + k] - m_vertices[3 * i0 + k];
            e2[k] = m_vertices[3 * i2 + k] - m_vertices[3 * i0 + k];
        }

        cross3(e1, e2, n);

        for(int k = 0; k < 3; k++){
            m_normals[3 * i0 + k] += n[k];
            m_normals[3 * i1 + k] += n[k];
            m_normals[3 * i2 + k] += n[k];
        }
    }

    for(size_t i = 0; i < m_normals.size(); i+=3){
        normalize3(&m_normals[i]);
    }


    size_t vSize = m_vertices.size() * sizeof(float);
    size_t nSize = m_normals.size() * sizeof(float);
    glNamedBufferStorage(m_vBuffer, vSize + nSize, nullptr, GL_DYNAMIC_STORAGE_BIT);
    glNamedBufferSubData(m_vBuffer, 0, vSize, m_vertices.data());
    glNamedBufferSubData(m_vBuffer, vSize, nSize, m_normals.data());
    glNamedBufferStorage(m_iBuffer, m_indices.size() * sizeof(unsigned int), m_indices.data(), 0);



    // Create an empty VAO (Vertex Array Object) that will store the
    // "plumbing diagram" of how to get the vertex data to the vertex
    // processor on the GPU.
    glCreateVertexArrays(1, &m_vao);

    // This example only has one data buffer; use index 0 for it. If
    // we, e.g., had vertices stored in one buffer and color in
    // another, we would use different binding sites (indices) for
    // each. The bindingIndex is the "input" to the VAO.
    const GLuint bindingIndex = 0;
    // Specify the data layout for binding site 0 of this VAO; where
    // does the raw data come from? The buffer (m_vBuffer), the start
    // offset (0), and the stride (sizeof(Vec2)), i.e., the number of
    // bytes between consecutive vertices.
    // CHANGED DATA TYPE FROM VEC2 TO FLOAT, AS WELL AS 3 * THAT VALUE
    glVertexArrayVertexBuffer(m_vao, bindingIndex, m_vBuffer, 0, 3 * sizeof(float));


    // The attribIndex is the "output" of the VAO and is the input to
    // the vertex shader
    //
    // This example only has one attribute; vPosition that will
    // receive the position data. Other examples may have color,
    // normals, etc.
    GLint attribIndex = m_shader->attributeLocation("vPosition");
    
    if (attribIndex < 0) {
        throw std::runtime_error("Could not get attribute index of vPosition");
    }

    GLint nAttrib = m_shader->attributeLocation("vNormal");
    if(nAttrib >=0){
        glVertexArrayVertexBuffer(m_vao, 1, m_vBuffer, vSize, 3 * sizeof(float));
        glVertexArrayAttribBinding(m_vao, nAttrib, 1);
        glVertexArrayAttribFormat(m_vao, nAttrib, 3, GL_FLOAT, GL_FALSE, 0);
        glEnableVertexArrayAttrib(m_vao, nAttrib);
    }

    glVertexArrayAttribBinding(m_vao, attribIndex, bindingIndex);

    // Attribute 0 has 2 components each of type GL_FLOAT, not to be
    // normalized (GL_FALSE). It starts at byte offset 0 within each
    // vertex.
    // CHANGED DATA TYPE FROM VEC2 TO FLOAT, AS WELL AS CHANGING 2 TO 3
    glVertexArrayAttribFormat(m_vao, attribIndex, 3, GL_FLOAT, GL_FALSE, 0);

    // Turn on the use of this attribute. Otherwise, the vertex shader
    // would never see it.
    glEnableVertexArrayAttrib(m_vao, attribIndex);
    
    // Specify the element buffer for the VAO. It supplies the vertex
    // numbers for indexed draws. The grouping, usage, and type of the
    // elements in m_iBuffer is specified when calling glDrawElements().
    glVertexArrayElementBuffer(m_vao, m_iBuffer);

    setIdentity(m_modelMat);

    return true;
}

void GeometryRender::loadTexture(const std::string& filename){
    int width, height, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &channels, 4);
    if(!data){
        throw std::runtime_error("Failed to load texture: " + filename);
        return;
    }

    glDeleteTextures(1, &m_texture); // delete old texture if it exists
    glCreateTextures(GL_TEXTURE_2D, 1, &m_texture); // create new texture
    glTextureStorage2D(m_texture, 1, GL_RGBA8, width, height); // allocate storage for texture
    glTextureSubImage2D(m_texture, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, data); // upload texture data
    glTextureParameteri(m_texture, GL_TEXTURE_WRAP_S, GL_REPEAT); // set texture wrapping mode
    glTextureParameteri(m_texture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); // set texture wrapping mode 
    glTextureParameteri(m_texture, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // set texture filtering mode
    glTextureParameteri(m_texture, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // set texture filtering mode

    stbi_image_free(data); // the image data equivalent of free (malloc)
}


// Render object
void GeometryRender::display(){

    if (!m_shader){ 
        throw std::logic_error("GeometryRender::initialize() must be called before display()"); 
    }

    // height is 0 when window is minimised, this stops crashing because of that
    if (m_windowHeight <= 0) return;

    const float nearPlane = 0.1f;
    float aspect = static_cast<float>(m_windowWidth) / static_cast<float>(m_windowHeight);
    
    // top, bottom, right, left, same logic as perspective methods in matrix.cpp
    float t, b, r, l;
    Mat4x4 P;


    if(projType == 0){
        float fovRad = fov * pi_f / 180.0f;
        t = nearPlane * std::tan(fovRad / 2.0f);
        b = -t;
        r = t * aspect;
        l = -r;
        perspective(P, l, r, b, t, nearPlane, farplane);
    } else {
        t = top;
        b = -t;
        r = t * aspect;
        l = -r;
        parallel(P, l, r, b, t, nearPlane, farplane, obliqueScale, obliqueAngleRad);
    }

    

    // Make the correct context current.
    makeCurrent();

    // Fill color and depth buffers with the "clear" values.
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Select shader program and plumbing (VAO) to use.
    m_shader->use();
    
    // to bind texture to the shader
    glBindTextureUnit(0, m_texture);


    // Transfer the model matrix to the shader.
    m_shader->setUniform("M", m_modelMat, GL_FALSE); // MOVED FROM initialize()
    m_shader->setUniform("V", m_viewMat, GL_FALSE);   // for changing viewing angle
    m_shader->setUniform("P", P, GL_FALSE); // something about the perspectives

    m_shader->setUniform("Ia", Ia);
    m_shader->setUniform("Il", Il);
    m_shader->setUniform("ka", ka);
    m_shader->setUniform("kd", kd);
    m_shader->setUniform("ks", ks);
    m_shader->setUniform("lightPos", lightPos);
    m_shader->setUniform("alpha", alpha);
    m_shader->setUniform("useTexture", useTexture);

    glBindVertexArray(m_vao);
    
    // Draw primitives as triangles (GL_TRIANGLES). Read
    // indices.size() indices in total, i.e., indices.size()/3
    // triangles. The indices are of type GL_UNSIGNED_INT and are read
    // from the element buffer of the currently bound VAO, starting at
    // byte offset 0.
    const size_t byteOffset = 0 * sizeof(unsigned int);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(m_indices.size()), GL_UNSIGNED_INT, BUFFER_OFFSET(byteOffset));

    // Unbind the VAO and program to make failures loud.
    glBindVertexArray(0);
    glUseProgram(0);

}


// HANDLING KEY BOUND TRANSFORMATIONS
void GeometryRender::onKey(int key, int action){
	// one 10deg turn per press
	if(action != GLFW_PRESS) return;
	
    // how much translation moves by
    const float step = 0.1f;
    float dx = 0.0f;
    float dy = 0.0f;
    float degrees = 0.0f;
	int axis = 0;
    

    // handles all key binds
    switch (key) {

        // model translation for part 1
    	case GLFW_KEY_J: dx = -step; break; //left
        case GLFW_KEY_L: dx = step; break;  //right
        case GLFW_KEY_K: dy = -step; break; // down
        case GLFW_KEY_I: dy = step; break; // up

        // camera translation for part 2 
	    case GLFW_KEY_A: moveCamera(-step, 0, 0); break;
		case GLFW_KEY_D: moveCamera(step, 0, 0);break;
		case GLFW_KEY_E: moveCamera(0, step, 0);break;
		case GLFW_KEY_Q: moveCamera(0, -step, 0);break;
        case GLFW_KEY_W: moveCamera(0, 0, -step); break; // cause forward is negative. death to opengl
		case GLFW_KEY_S: moveCamera(0, 0, step); break;

        // model rotation for part 1
        case GLFW_KEY_UP:    degrees =  10.0f; axis = 0;  break;
		case GLFW_KEY_DOWN:  degrees = -10.0f; axis = 0;  break;
		case GLFW_KEY_LEFT:  degrees = -10.0f; axis = 1; break;
		case GLFW_KEY_RIGHT: degrees =  10.0f; axis = 1; break;

        default: break;
	}


    if (dx != 0.0f || dy != 0.0f) {
        Mat4x4 translation;
        makeTranslation(translation, dx, dy, 0.0f);
        applyTransform(translation, m_modelMat);
        return;
    }

    if (degrees != 0.0f) {
        Mat4x4 rotation;
        makeRotation(rotation, axis, degrees * (3.14159265f / 180.0f));
        applyTransform(rotation, m_modelMat);
    }
    
}

// made a new version since the old o key handling was deleted
void GeometryRender::loadFile(const std::string& path) { 
    loadGeometry(path); 
}




// helper function for translation
void GeometryRender::moveCamera(float dx, float dy, float dz){
    float x[3], y[3], z[3];
    
    // z = normalise p0 - pref
    for(int i = 0; i < 3; i++){
        z[i] = m_p0[i] - m_pref[i];
    }
    normalize3(z);

    // x = normalise vup cross z
    cross3(m_vup, z, x);
    normalize3(x);

    // y = z cross x
    cross3(z, x, y);

    cameraAxes(x, y, z);

    for (int i = 0; i < 3; i++) {
        float s = dx * x[i] + dy * y[i] + dz * z[i];
        m_p0[i]   += s;
        m_pref[i] += s;
    }
    
    view(m_viewMat, m_p0, m_pref, m_vup);
}


void GeometryRender::onMouseDrag(double dx, double dy){
    // rotation sensitivity
    const float sens = 0.005f;

    float yaw = -static_cast<float>(dx) * sens;
    float pitch = -static_cast<float>(dy) * sens;

    float x[3], y[3], z[3];

    // dostamce between camera and reference point
    float diff[3];
    for(int i = 0; i < 3; i++){
        diff[i] = m_pref[i] - m_p0[i]; 
    }
    float d = std::sqrt(diff[0]*diff[0] + diff[1]*diff[1] + diff[2]*diff[2]);

    // yaw
    cameraAxes(x, y, z);
    for(int i = 0; i < 3; i++){
        m_pref[i] = m_p0[i] + d * (-std::sin(yaw) * x[i] - std::cos(yaw) * z[i]);
    }


    // pitch
    cameraAxes(x, y, z);
    for(int i = 0; i < 3; i++){
        m_pref[i] = m_p0[i] + d * (std::sin(pitch) * y[i] - std::cos(pitch) * z[i]);
        m_vup[i] = (std::cos(pitch) * y[i]) + (std::sin(pitch) * z[i]);
    }

    // rebuild the view
    view(m_viewMat, m_p0, m_pref, m_vup);
}



void GeometryRender::cameraAxes(float x[3], float y[3], float z[3]) const{
    for(int i = 0; i < 3; i++){
        z[i] = m_p0[i] - m_pref[i];
    }
    normalize3(z);
    cross3(m_vup, z, x);
    normalize3(x);
    cross3(z, x, y);
}