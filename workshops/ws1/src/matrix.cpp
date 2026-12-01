#include "matrix.h"


namespace {

    float& elem(Mat4x4& m, int row, int col){
        return m[(col - 1) * 4 + (row - 1)];
    }

    float elem(const Mat4x4& m, int row, int col){
        return m[(col - 1) * 4 + (row - 1)];
    }
 
    void cross(const float a[3], const float b[3], float out[3]) {
        out[0] = a[1]*b[2] - a[2]*b[1]; 
        out[1] = a[2]*b[0] - a[0]*b[2];
        out[2] = a[0]*b[1] - a[1]*b[0];
    }

    void normalize(float a[3]) {
        float len = std::sqrt(a[0]*a[0] + a[1]*a[1] + a[2]*a[2]); 
        a[0] /= len;
        a[1] /= len;
        a[2] /= len;
    }
} 


void setIdentity(Mat4x4& m){
    for(int row = 1; row <= 4; ++row){
        for(int col = 1; col <= 4; ++col){
            elem(m, row, col) = (row == col) ? 1.0f : 0.f;
        }
    }
}


// set M = transformation matrix * M
void applyTransform(const Mat4x4& transform, Mat4x4& m) {
    Mat4x4 result{};
    for (int row = 1; row <= 4; ++row){
        for (int col = 1; col <= 4; ++col){
            for (int k = 1; k <= 4; ++k){
                elem(result, row, col) += elem(transform, row, k) * elem(m, k, col);
            }
        }
    }

    for (int i = 0; i < 16; ++i) { m[i] = result[i];}
}

void makeTranslation(Mat4x4& t, float x, float y, float z){

    setIdentity(t);
    elem(t, 1, 4) = x;
    elem(t, 2, 4) = y;
    elem(t, 3, 4) = z;
}

void makeScale(Mat4x4& s, float x, float y, float z){
    setIdentity(s);
    elem(s, 1, 1) = x;
    elem(s, 2, 2) = y;
    elem(s, 3, 3) = z;
}

void makeRotation(Mat4x4& r, int axis, float radians) {
    setIdentity(r);
    
    const float c = std::cos(radians);
    const float s = std::sin(radians);

    // X rotates Y and Z
    if (axis == 0){            
        elem(r, 2, 2) = c; elem(r, 2, 3) = -s;
        elem(r, 3, 2) = s; elem(r, 3, 3) = c;
    }

    // Y rotates X and Z
    else if (axis == 1){     
        elem(r, 1, 1) = c; elem(r, 1, 3) = s;
        elem(r, 3, 1) = -s; elem(r, 3, 3) = c;
    } 

    // Z rotates X and Y
    else{                   
        elem(r, 1, 1) = c; elem(r, 1, 2) = -s;
        elem(r, 2, 1) = s; elem(r, 2, 2) = c;
    }
} 

void view(Mat4x4& V, const float p0[3], const float pref[3], const float vup[3]){
    float n[3], u[3], v[3];

    // n = normalize(p0 - pref)
    n[0] = p0[0] - pref[0];
    n[1] = p0[1] - pref[1];
    n[2] = p0[2] - pref[2];
    normalize(n);

    // u = normalize(cross(vup, n))
    // void cross(const float a[3], const float b[3], float out[3])
    cross(vup, n, u);
    normalize(u);

    // v = cross(n, u)
    cross(n, u, v);

    // Rotation part: rows are u, v, n
    setIdentity(V);

    // fill the array
    elem(V, 1, 1) = u[0];
    elem(V, 1, 2) = u[1]; 
    elem(V, 1, 3) = u[2];
    elem(V, 2, 1) = v[0];
    elem(V, 2, 2) = v[1]; 
    elem(V, 2, 3) = v[2];
    elem(V, 3, 1) = n[0];
    elem(V, 3, 2) = n[1]; 
    elem(V, 3, 3) = n[2];

    // multiply by T(-p0) on the right: V = R * T(-p0)
    Mat4x4 T;
    makeTranslation(T, -p0[0], -p0[1], -p0[2]);
    applyTransform(V, T);
    
    for (int i = 0; i < 16; ++i){ 
        V[i] = T[i]; 
    }
}

// changing the perspective of the file
// letters stand for left, right, bottom, top, near and far
void perspective(Mat4x4& P, float l, float r, float b, float t, float n, float f){

    for(int i = 0; i < 16; ++i){P[i] = 0.0f;}

    elem(P, 1, 1) = 2*n / (r - l);
    elem(P, 1, 3) = (r + l) / (r - l);
    elem(P, 2, 2) = 2*n / (t - b);
    elem(P, 2, 3) = (t + b)/(t - b);
    elem(P, 3, 3) = -(f + n)/(f - n);
    elem(P, 3, 4) = -2*f*n / (f - n);
    elem(P, 4, 3) = -1; 

}



void parallel(Mat4x4& P, float l, float r, float b, float t, float n, float f, float a, float phi){

    // ST: scale and translate box to NDC form
    Mat4x4 ST;
    setIdentity(ST);
    elem(ST, 1, 1) =  2 / (r - l);
    elem(ST, 1, 4) = -(r + l) / (r - l);
    elem(ST, 2, 2) =  2 / (t - b);
    elem(ST, 2, 4) = -(t + b) / (t - b);
    elem(ST, 3, 3) = -2 / (f - n);
    elem(ST, 3, 4) = -(f + n) / (f - n);

    // H: oblique shear
    Mat4x4 H;
    setIdentity(H);
    elem(H, 1, 3) = a * std::cos(phi);
    elem(H, 2, 3) = a * std::sin(phi);
    
    applyTransform(ST, H);

    for(int i = 0; i < 16; i++){
        P[i] = H[i]; 
    }
}