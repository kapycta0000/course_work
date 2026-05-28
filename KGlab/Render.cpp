#include "Render.h"
#include "GUItextRectangle.h"

#include <windows.h>
#include <GL/gl.h>
#include <GL/glu.h>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <cmath>
#include <vector>
#include <array>
#include <cstring>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifdef _DEBUG
#include <Debugapi.h>
struct debug_print {
    template <class C> debug_print& operator<<(const C& a) {
        OutputDebugStringA((std::stringstream() << a).str().c_str());
        return *this;
    }
} debout;
#else
struct debug_print {
    template <class C> debug_print& operator<<(const C& a) { return *this; }
} debout;
#endif

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "MyOGL.h"
extern OpenGL gl;
#include "Light.h"
Light light;
#include "Camera.h"
Camera camera;

bool texturing = true;
bool lightning = true;
bool alpha = false;

void switchModes(OpenGL* sender, KeyEventArg arg) {
    auto key = LOWORD(MapVirtualKeyA(arg.key, MAPVK_VK_TO_CHAR));
    switch (key) {
    case 'L': lightning = !lightning; break;
    case 'T': texturing = !texturing; break;
    case 'A': alpha = !alpha; break;
    }
}

GuiTextRectangle text;

GLuint texId;
GLuint texTopId;

struct Point { double x, y, z; };

Point calcNormal(const Point& A, const Point& B, const Point& C) {
    Point BA = { A.x - B.x, A.y - B.y, A.z - B.z };
    Point BC = { C.x - B.x, C.y - B.y, C.z - B.z };
    Point N = {
        BA.y * BC.z - BA.z * BC.y,
        -BA.x * BC.z + BA.z * BC.x,
        BA.x * BC.y - BA.y * BC.x
    };
    double len = sqrt(N.x * N.x + N.y * N.y + N.z * N.z);
    if (len > 1e-10) { N.x /= len; N.y /= len; N.z /= len; }
    return N;
}

void initRender() {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    int x, y, n;
    unsigned char* data = stbi_load("texture.png", &x, &y, &n, 4);
    if (data) {
        unsigned char* _tmp = new unsigned char[x * 4];
        for (int i = 0; i < y / 2; ++i) {
            std::memcpy(_tmp, data + i * x * 4, x * 4);
            std::memcpy(data + i * x * 4, data + (y - 1 - i) * x * 4, x * 4);
            std::memcpy(data + (y - 1 - i) * x * 4, _tmp, x * 4);
        }
        delete[] _tmp;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glGenTextures(1, &texTopId);
    glBindTexture(GL_TEXTURE_2D, texTopId);
    data = stbi_load("texture_alpha.png", &x, &y, &n, 4);
    if (!data) data = stbi_load("texture.png", &x, &y, &n, 4);
    if (data) {
        unsigned char* _tmp = new unsigned char[x * 4];
        for (int i = 0; i < y / 2; ++i) {
            std::memcpy(_tmp, data + i * x * 4, x * 4);
            std::memcpy(data + i * x * 4, data + (y - 1 - i) * x * 4, x * 4);
            std::memcpy(data + (y - 1 - i) * x * 4, _tmp, x * 4);
        }
        delete[] _tmp;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, x, y, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        stbi_image_free(data);
    }
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    camera.caclulateCameraPos();
    gl.WheelEvent.reaction(&camera, &Camera::Zoom);
    gl.MouseMovieEvent.reaction(&camera, &Camera::MouseMovie);
    gl.MouseLeaveEvent.reaction(&camera, &Camera::MouseLeave);
    gl.MouseLdownEvent.reaction(&camera, &Camera::MouseStartDrag);
    gl.MouseLupEvent.reaction(&camera, &Camera::MouseStopDrag);

    gl.MouseMovieEvent.reaction(&light, &Light::MoveLight);
    gl.KeyDownEvent.reaction(&light, &Light::StartDrug);
    gl.KeyUpEvent.reaction(&light, &Light::StopDrug);

    light.SetPosition(15, 10, 10);
    gl.KeyDownEvent.reaction(switchModes);
    text.setSize(512, 180);
    camera.setPosition(25, 20, 25);
}

void Render(double delta_time) {
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    if (gl.isKeyPressed('F')) light.SetPosition(camera.x(), camera.y(), camera.z());
    camera.SetUpCamera();
    light.SetUpLight();
    gl.DrawAxes();

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    if (lightning) glEnable(GL_LIGHTING);
    if (texturing) { glEnable(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, 0); }
    if (alpha) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    float amb[] = { 0.2, 0.2, 0.1, 1. };
    float dif[] = { 0.4, 0.65, 0.5, 1. };
    float spec[] = { 0.9, 0.8, 0.3, 1. };
    float sh = 0.2f * 256;
    glMaterialfv(GL_FRONT, GL_AMBIENT, amb);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, dif);
    glMaterialfv(GL_FRONT, GL_SPECULAR, spec);
    glMaterialf(GL_FRONT, GL_SHININESS, sh);
    glShadeModel(GL_SMOOTH);

    const double h = 6.0;
    const double zb = 0.0, zt = h;
    const double cx = 0.0, cy = 0.0;
    const double uvScale = 0.05;

    std::vector<std::array<double, 2>> p = {
        {-7,  5}, { 0,  1}, { 3,  6}, { 2,  1},
        { 9, -3}, { 4, -7}, { 0, -1}, {-8, -2}
    };

    double vx = p[5][0] - p[4][0], vy = p[5][1] - p[4][1];
    double vlen = sqrt(vx * vx + vy * vy);
    double nx = -vy / vlen, ny = vx / vlen;
    const double R = 1.5;
    const int segs = 20;
    std::vector<std::array<double, 2>> bulgePts(segs + 1);
    for (int i = 0; i <= segs; i++) {
        double t = i / (double)segs;
        double bx = p[4][0] + t * (p[5][0] - p[4][0]);
        double by = p[4][1] + t * (p[5][1] - p[4][1]);
        double bulge = R * sin(t * M_PI);
        bulgePts[i] = { bx + bulge * nx, by + bulge * ny };
    }

    const double Ox = -11.0, Oy = 2.0;
    const int arcK = 20;
    std::vector<std::array<double, 2>> arcPts(arcK + 1);
    double dx = p[7][0] - Ox, dy = p[7][1] - Oy;
    double totalAngle = M_PI / 2.0, delta = totalAngle / arcK;
    double c = cos(delta), s = sin(delta);
    arcPts[0] = { p[7][0], p[7][1] };
    for (int k = 0; k < arcK; k++) {
        double new_dx = c * dx - s * dy;
        double new_dy = s * dx + c * dy;
        dx = new_dx; dy = new_dy;
        arcPts[k + 1] = { Ox + dx, Oy + dy };
    }
    arcPts[arcK] = { p[0][0], p[0][1] };

    if (texturing) glBindTexture(GL_TEXTURE_2D, texId);
    glBegin(GL_TRIANGLES);
    glNormal3d(0, 0, -1);

    int straightEdges[][2] = { {0,1}, {1,2}, {2,3}, {3,4}, {5,6}, {6,7} };
    for (auto& e : straightEdges) {
        int i = e[0], j = e[1];
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zb);
        glTexCoord2d(0.5 + p[i][0] * uvScale, 0.5 + p[i][1] * uvScale); glVertex3d(p[i][0], p[i][1], zb);
        glTexCoord2d(0.5 + p[j][0] * uvScale, 0.5 + p[j][1] * uvScale); glVertex3d(p[j][0], p[j][1], zb);
    }
    for (int i = 0; i < segs; i++) {
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zb);
        glTexCoord2d(0.5 + bulgePts[i][0] * uvScale, 0.5 + bulgePts[i][1] * uvScale); glVertex3d(bulgePts[i][0], bulgePts[i][1], zb);
        glTexCoord2d(0.5 + bulgePts[i + 1][0] * uvScale, 0.5 + bulgePts[i + 1][1] * uvScale); glVertex3d(bulgePts[i + 1][0], bulgePts[i + 1][1], zb);
    }
    for (int k = 0; k < arcK; k++) {
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zb);
        glTexCoord2d(0.5 + arcPts[k][0] * uvScale, 0.5 + arcPts[k][1] * uvScale); glVertex3d(arcPts[k][0], arcPts[k][1], zb);
        glTexCoord2d(0.5 + arcPts[k + 1][0] * uvScale, 0.5 + arcPts[k + 1][1] * uvScale); glVertex3d(arcPts[k + 1][0], arcPts[k + 1][1], zb);
    }
    glEnd();

    glBegin(GL_QUADS);
    for (auto& e : straightEdges) {
        int i = e[0], j = e[1];
        Point A = { p[i][0], p[i][1], zb };
        Point B = { p[j][0], p[j][1], zb };
        Point C = { p[j][0], p[j][1], zt };
        Point N = calcNormal(A, B, C);
        glNormal3d(N.x, N.y, N.z);
        double u0 = 0.0, u1 = 0.0;
        glTexCoord2d(0, 0); glVertex3d(p[i][0], p[i][1], zb);
        glTexCoord2d(1, 0); glVertex3d(p[j][0], p[j][1], zb);
        glTexCoord2d(1, 1); glVertex3d(p[j][0], p[j][1], zt);
        glTexCoord2d(0, 1); glVertex3d(p[i][0], p[i][1], zt);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int i = 0; i <= segs; i++) {
        glNormal3d(nx, ny, 0);
        double u = (double)i / segs;
        glTexCoord2d(u, 0); glVertex3d(bulgePts[i][0], bulgePts[i][1], zb);
        glTexCoord2d(u, 1); glVertex3d(bulgePts[i][0], bulgePts[i][1], zt);
    }
    glEnd();

    glBegin(GL_QUAD_STRIP);
    for (int k = 0; k <= arcK; k++) {
        double rx = arcPts[k][0] - Ox, ry = arcPts[k][1] - Oy;
        double rlen = sqrt(rx * rx + ry * ry);
        if (rlen > 1e-10) { rx /= rlen; ry /= rlen; }
        glNormal3d(rx, ry, 0);
        double u = (double)k / arcK;
        glTexCoord2d(u, 0); glVertex3d(arcPts[k][0], arcPts[k][1], zb);
        glTexCoord2d(u, 1); glVertex3d(arcPts[k][0], arcPts[k][1], zt);
    }
    glEnd();

    if (alpha) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
    if (texturing) glBindTexture(GL_TEXTURE_2D, texTopId);
    glColor4d(1.0, 1.0, 1.0, 0.5);

    glBegin(GL_TRIANGLES);
    glNormal3d(0, 0, 1);

    for (auto& e : straightEdges) {
        int i = e[0], j = e[1];
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zt);
        glTexCoord2d(0.5 + p[i][0] * uvScale, 0.5 + p[i][1] * uvScale); glVertex3d(p[i][0], p[i][1], zt);
        glTexCoord2d(0.5 + p[j][0] * uvScale, 0.5 + p[j][1] * uvScale); glVertex3d(p[j][0], p[j][1], zt);
    }
    for (int i = 0; i < segs; i++) {
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zt);
        glTexCoord2d(0.5 + bulgePts[i][0] * uvScale, 0.5 + bulgePts[i][1] * uvScale); glVertex3d(bulgePts[i][0], bulgePts[i][1], zt);
        glTexCoord2d(0.5 + bulgePts[i + 1][0] * uvScale, 0.5 + bulgePts[i + 1][1] * uvScale); glVertex3d(bulgePts[i + 1][0], bulgePts[i + 1][1], zt);
    }
    for (int k = 0; k < arcK; k++) {
        glTexCoord2d(0.5, 0.5); glVertex3d(cx, cy, zt);
        glTexCoord2d(0.5 + arcPts[k][0] * uvScale, 0.5 + arcPts[k][1] * uvScale); glVertex3d(arcPts[k][0], arcPts[k][1], zt);
        glTexCoord2d(0.5 + arcPts[k + 1][0] * uvScale, 0.5 + arcPts[k + 1][1] * uvScale); glVertex3d(arcPts[k + 1][0], arcPts[k + 1][1], zt);
    }
    glEnd();

    glColor4d(1.0, 1.0, 1.0, 1.0);
    if (!alpha) glDisable(GL_BLEND);

    light.DrawLightGizmo();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, gl.getWidth() - 1, 0, gl.getHeight() - 1, 0, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    std::wstringstream ss;
    ss << std::fixed << std::setprecision(3)
        << "T - " << (texturing ? L"[вкл]выкл" : L"вкл[выкл]") << L" текстур\n"
        << "L - " << (lightning ? L"[вкл]выкл" : L"вкл[выкл]") << L" освещение\n"
        << "A - " << (alpha ? L"[вкл]выкл" : L"вкл[выкл]") << L" альфа";

    text.setPosition(10, gl.getHeight() - 10 - 180);
    text.setText(ss.str().c_str());
    text.Draw();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();
}