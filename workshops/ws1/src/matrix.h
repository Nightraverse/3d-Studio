#pragma once

#include "3dstudio.h"  // Mat4x4
#include "fileReader.h"
#include "geometryrender.h"
#include <stdexcept>
#include <cmath>

void setIdentity(Mat4x4& m);
void applyTransform(const Mat4x4& transform, Mat4x4& m);
void makeTranslation(Mat4x4& t, float x, float y, float z);
void makeScale(Mat4x4& s, float x, float y, float z);
void makeRotation(Mat4x4& r, int axis, float radians);
void view(Mat4x4& V, const float p0[3], const float pref[3], const float vup[3]);
void perspective(Mat4x4& P, float l, float r, float b, float t, float n, float f);
void parallel(Mat4x4& P, float l, float r, float b, float t, float n, float f, float a, float phi);