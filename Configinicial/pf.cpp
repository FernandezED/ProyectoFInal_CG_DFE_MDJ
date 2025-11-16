#include <iostream>
#include <vector>
#include <array>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdlib>
#include <ctime>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/constants.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "Shader.h"
#include "Camera.h"

// Librerías para carga de modelos 3D
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// Configuración de ventana y cámara
static const GLuint WIDTH = 1280, HEIGHT = 720;
int SCREEN_WIDTH, SCREEN_HEIGHT;
Camera camera(glm::vec3(0.0f, 1.25f, 4.4f));
GLfloat lastX = WIDTH / 2.0f, lastY = HEIGHT / 2.0f;
bool keys[1024] = { false };
bool firstMouse = true;
GLfloat deltaTime = 0.0f, lastFrame = 0.0f;

// Declaraciones de funciones de callback
void KeyCallback(GLFWwindow*, int, int, int, int);
void MouseCallback(GLFWwindow*, double, double);
void DoMovement();

// Estados de animación y controles
static bool g_toggleQ = false;      // Puerta de piedra (Casa Patricio)
static bool g_toggleLamp = false;   // Lámpara 
static bool g_toggleMoon = false;   // Modo noche/luna
static bool g_toggleBoat = false;   // Movimiento del boatmobile

// Animación del boatmobile - órbita circular alrededor de la casa
static bool g_boatMoving = false;
static float g_boatAngle = 0.0f;
static float g_boatSpeed = glm::radians(25.0f);
static float g_boatRadius = 2.6f;
static float g_boatHeight = 0.08f;
static float g_boatScale = 0.35f;

// Controles Casa de Arenita
bool gSpinWheel = false;           // Rueda de hamster (tecla R)
float gWheelAngle = 0.0f;
float gWheelSpeed = 2.8f;

bool gDoorExtOpen = false;         // Puerta exterior (tecla F)
bool gDoorIntOpen = false;         // Puerta interior (tecla G)
float gDoorExtAng = 0.0f;
float gDoorIntAng = 0.0f;
const float kDoorOpenAngle = glm::radians(105.0f);
const float kDoorSpeed = glm::radians(180.0f);

bool gShowTexasSign = true;        // Cartel de Texas (tecla T)
bool gWindEffectActive = false;    // Efecto de viento en cartel
float gWindEffectTime = 0.0f;
const float kWindEffectDuration = 3.0f;

// Sistema de keyframes para animación de Karen
static inline float clampf(float v, float lo, float hi) {
    return std::max(lo, std::min(v, hi));
}

#define MAX_FRAMES 10
int i_max_steps = 120;
int i_curr_steps = 0;

// Estructura para almacenar keyframes de animación
struct FRAME {
    float posX, posY, posZ;    // Posición
    float rotY;                // Rotación Y
    float headYaw;             // Rotación de cabeza
    float incX, incY, incZ;    // Incrementos de posición
    float rotYInc;             // Incremento de rotación
    float headYawInc;          // Incremento de rotación de cabeza
};

FRAME KeyFrame[MAX_FRAMES];
int FrameIndex = 0;
int playIndex = 0;
bool play = false;

// Estado actual de Karen
float karenPosX = -0.6f;
float karenPosY = 0.0f;
float karenPosZ = +1.65f;
float karenRotY = 10.0f;
float karenHeadYaw = 0.0f;
const float HEAD_YAW_LIMIT = 15.0f;

// Guarda el estado actual como keyframe
void saveFrame() {
    if (FrameIndex >= MAX_FRAMES) {
        std::cout << "Límite de keyframes alcanzado (" << MAX_FRAMES << ")\n";
        return;
    }
    KeyFrame[FrameIndex].posX = karenPosX;
    KeyFrame[FrameIndex].posY = karenPosY;
    KeyFrame[FrameIndex].posZ = karenPosZ;
    KeyFrame[FrameIndex].rotY = karenRotY;
    KeyFrame[FrameIndex].headYaw = karenHeadYaw;
    KeyFrame[FrameIndex].incX = KeyFrame[FrameIndex].incY = KeyFrame[FrameIndex].incZ = 0.0f;
    KeyFrame[FrameIndex].rotYInc = KeyFrame[FrameIndex].headYawInc = 0.0f;
    FrameIndex++;
    std::cout << "Frame guardado: " << FrameIndex << "\n";
}

// Reinicia Karen al primer keyframe
void resetElements() {
    if (FrameIndex == 0) return;
    karenPosX = KeyFrame[0].posX;
    karenPosY = KeyFrame[0].posY;
    karenPosZ = KeyFrame[0].posZ;
    karenRotY = KeyFrame[0].rotY;
    karenHeadYaw = clampf(KeyFrame[0].headYaw, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
}

// Calcula interpolación entre keyframes
void interpolation() {
    KeyFrame[playIndex].incX = (KeyFrame[playIndex + 1].posX - KeyFrame[playIndex].posX) / i_max_steps;
    KeyFrame[playIndex].incY = (KeyFrame[playIndex + 1].posY - KeyFrame[playIndex].posY) / i_max_steps;
    KeyFrame[playIndex].incZ = (KeyFrame[playIndex + 1].posZ - KeyFrame[playIndex].posZ) / i_max_steps;
    KeyFrame[playIndex].rotYInc = (KeyFrame[playIndex + 1].rotY - KeyFrame[playIndex].rotY) / i_max_steps;
    float h0 = clampf(KeyFrame[playIndex].headYaw, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
    float h1 = clampf(KeyFrame[playIndex + 1].headYaw, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
    KeyFrame[playIndex].headYawInc = (h1 - h0) / i_max_steps;
}

// Ejecuta animación por keyframes
void Animation() {
    if (!play) return;

    if (i_curr_steps >= i_max_steps) {
        playIndex++;
        if (playIndex > FrameIndex - 2) {
            playIndex = 0;
            play = false;
            std::cout << "Animación terminada\n";
        }
        else {
            i_curr_steps = 0;
            interpolation();
        }
    }
    else {
        karenPosX += KeyFrame[playIndex].incX;
        karenPosY += KeyFrame[playIndex].incY;
        karenPosZ += KeyFrame[playIndex].incZ;
        karenRotY += KeyFrame[playIndex].rotYInc;
        karenHeadYaw = clampf(karenHeadYaw + KeyFrame[playIndex].headYawInc, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
        i_curr_steps++;
    }
}

// Máquina de estados finitos para movimiento automático de Karen
bool gKarenAuto = false;

enum class KAState { PAUSE, MOVE_FWD, HEAD_SWEEP, TURN_L, MOVE_FWD2, TURN_R, MOVE_BACK };
KAState gKAState = KAState::PAUSE;
float gKA_timer = 0.0f;
float gKA_stateDur = 0.0f;
float gKA_headDir = +1.0f;

// Parámetros de movimiento automático
const float KA_MOVE_SPEED = 0.55f;
const float KA_TURN_SPEED = 28.0f;
const float KA_HEAD_SPEED = 40.0f;

// Límites del área de movimiento
const float KX_MIN = -1.25f, KX_MAX = 1.25f;
const float KZ_MIN = 0.80f, KZ_MAX = 3.05f;

// Mantiene a Karen dentro de los límites
static void ClampKarenXZ() {
    karenPosY = 0.0f;
}

// Mueve a Karen hacia adelante/atrás
static void MoveKarenForward(float dist) {
    float yaw = glm::radians(karenRotY);
    karenPosX += std::sin(yaw) * dist;
    karenPosZ += std::cos(yaw) * dist;
}

// Cambia estado de la máquina de estados
static void SetKAState(KAState s, float dur) {
    gKAState = s;
    gKA_stateDur = dur;
    gKA_timer = 0.0f;
}

// Inicia modo automático
static void StartKarenAuto() {
    gKarenAuto = true;
    play = false;
    gKA_headDir = +1.0f;
    karenHeadYaw = clampf(karenHeadYaw, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
    SetKAState(KAState::PAUSE, 0.8f);
    std::cout << "[KAREN AUTO] Activado\n";
}

// Detiene modo automático
static void StopKarenAuto() {
    gKarenAuto = false;
    std::cout << "[KAREN AUTO] Desactivado\n";
}

// Actualiza estado de la máquina de estados
static void UpdateKarenAuto(float dt) {
    if (!gKarenAuto) return;
    gKA_timer += dt;

    switch (gKAState) {
    case KAState::PAUSE:
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::MOVE_FWD, 1.8f);
        break;

    case KAState::MOVE_FWD:
        MoveKarenForward(KA_MOVE_SPEED * dt);
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::HEAD_SWEEP, 2.4f);
        break;

    case KAState::HEAD_SWEEP: {
        karenHeadYaw += gKA_headDir * KA_HEAD_SPEED * dt;
        if (karenHeadYaw >= HEAD_YAW_LIMIT) {
            karenHeadYaw = HEAD_YAW_LIMIT;
            gKA_headDir = -1.0f;
        }
        if (karenHeadYaw <= -HEAD_YAW_LIMIT) {
            karenHeadYaw = -HEAD_YAW_LIMIT;
            gKA_headDir = +1.0f;
        }
        if (gKA_timer >= gKA_stateDur) {
            karenHeadYaw = 0.0f;
            SetKAState(KAState::TURN_L, 1.15f);
        }
    } break;

    case KAState::TURN_L:
        karenRotY += KA_TURN_SPEED * dt;
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::MOVE_FWD2, 1.5f);
        break;

    case KAState::MOVE_FWD2:
        MoveKarenForward(KA_MOVE_SPEED * dt);
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::TURN_R, 1.15f);
        break;

    case KAState::TURN_R:
        karenRotY -= KA_TURN_SPEED * dt;
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::MOVE_BACK, 1.5f);
        break;

    case KAState::MOVE_BACK:
        MoveKarenForward(-KA_MOVE_SPEED * dt);
        if (gKA_timer >= gKA_stateDur) SetKAState(KAState::PAUSE, 0.9f);
        break;
    }

    ClampKarenXZ();
    karenHeadYaw = clampf(karenHeadYaw, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
}

// Estructuras para mallas geométricas
struct MeshSimple {
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
    GLenum primitive = GL_TRIANGLES;
};

struct TexVertex {
    glm::vec3 p;    // Posición
    glm::vec3 c;    // Color
    glm::vec2 uv;   // Coordenadas UV
};

struct TexMesh {
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
    GLenum primitive = GL_TRIANGLES;
};

// Crea malla simple con solo posiciones
static MeshSimple makeMeshPos(const std::vector<glm::vec3>& verts, GLenum prim = GL_TRIANGLES) {
    MeshSimple m;
    m.primitive = prim;
    m.count = (GLsizei)verts.size();

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);

    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(glm::vec3), verts.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (GLvoid*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
    return m;
}

// Dibuja malla simple
static void drawMesh(const MeshSimple& m) {
    glBindVertexArray(m.vao);
    glDrawArrays(m.primitive, 0, m.count);
    glBindVertexArray(0);
}

// Crea malla con texturas
static TexMesh makeTexMesh(const std::vector<TexVertex>& v, GLenum prim = GL_TRIANGLES) {
    TexMesh m;
    m.count = (GLsizei)v.size();
    m.primitive = prim;

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);

    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(TexVertex), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, p));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, c));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, uv));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return m;
}

// Dibuja malla texturizada
static void drawTexMesh(Shader& sh, const TexMesh& m, const glm::mat4& M, GLuint tex) {
    sh.Use();
    glUniformMatrix4fv(glGetUniformLocation(sh.Program, "model"), 1, GL_FALSE, glm::value_ptr(M));
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(sh.Program, "ourTexture"), 0);
    glBindVertexArray(m.vao);
    glDrawArrays(m.primitive, 0, m.count);
    glBindVertexArray(0);
}

// Carga textura 2D con parámetros de wrap personalizados
static GLuint loadTexture2DWithWrap(const char* path, GLint wrapS, GLint wrapT, bool flip = true) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapS);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int w, h, n;
    stbi_set_flip_vertically_on_load(flip);
    unsigned char* img = stbi_load(path, &w, &h, &n, 0);

    if (!img) {
        std::cerr << "No pude cargar textura: " << path << "\n";
        return 0;
    }

    GLenum fmt = (n == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, img);
    glGenerateMipmap(GL_TEXTURE_2D);

    stbi_image_free(img);
    return tex;
}

// Carga textura 2D con wrap por defecto (REPEAT)
static GLuint loadTexture2D(const char* path, bool flip = true) {
    return loadTexture2DWithWrap(path, GL_REPEAT, GL_REPEAT, flip);
}

// Crea textura sólida de un color
static GLuint makeSolidTexRGBA(unsigned char r, unsigned char g, unsigned char b, unsigned char a = 255) {
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    unsigned char px[4] = { r, g, b, a };
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);

    return tex;
}

// Crea textura radial para la luna
static GLuint makeRadialDiscTexture(int N = 256, float radius = 0.85f, float feather = 0.10f,
    glm::vec3 color = glm::vec3(1.0f), float alpha = 1.0f) {

    std::vector<unsigned char> img(N * N * 4);
    float cx = (N - 1) * 0.5f, cy = (N - 1) * 0.5f;

    for (int y = 0; y < N; ++y) {
        for (int x = 0; x < N; ++x) {
            float dx = (x - cx) / cx, dy = (y - cy) / cy;
            float r = std::sqrt(dx * dx + dy * dy);
            float a = 0.0f;

            if (r <= radius) a = alpha;
            else if (r <= radius + feather) a = alpha * (1.0f - (r - radius) / feather);

            int idx = (y * N + x) * 4;
            img[idx + 0] = (unsigned char)glm::clamp(color.r * 255.0f, 0.0f, 255.0f);
            img[idx + 1] = (unsigned char)glm::clamp(color.g * 255.0f, 0.0f, 255.0f);
            img[idx + 2] = (unsigned char)glm::clamp(color.b * 255.0f, 0.0f, 255.0f);
            img[idx + 3] = (unsigned char)glm::clamp(a * 255.0f, 0.0f, 255.0f);
        }
    }

    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, N, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, img.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    return tex;
}

// Funciones para crear primitivas geométricas
static MeshSimple makeDisk(float r, float y, int seg) {
    std::vector<glm::vec3> v;
    v.reserve((seg + 1) * 3);
    glm::vec3 C(0, y, 0);

    for (int i = 0; i <= seg; i++) {
        float a = (float)i * glm::two_pi<float>() / seg;
        float a2 = (float)(i + 1) * glm::two_pi<float>() / seg;
        v.push_back(C);
        v.push_back({ r * std::cos(a), y, r * std::sin(a) });
        v.push_back({ r * std::cos(a2), y, r * std::sin(a2) });
    }
    return makeMeshPos(v, GL_TRIANGLES);
}

static TexMesh makeDiskUV(float r, float y, int seg, float uScale = 1.0f, float vScale = 1.0f, float angleOffsetDeg = 0.0f) {
    std::vector<TexVertex> v;
    v.reserve((seg + 1) * 3);
    glm::vec3 W(1, 1, 1);
    float ao = glm::radians(angleOffsetDeg);

    auto uvFromA = [&](float a) {
        return glm::vec2(.5f + .5f * std::cos(a + ao), .5f + .5f * std::sin(a + ao)) * glm::vec2(uScale, vScale);
        };

    for (int i = 0; i <= seg; i++) {
        float a = (float)i * glm::two_pi<float>() / seg;
        float a2 = (float)(i + 1) * glm::two_pi<float>() / seg;
        v.push_back({ {0, y, 0}, W, {.5f * uScale, .5f * vScale} });
        v.push_back({ {r * std::cos(a), y, r * std::sin(a)}, W, uvFromA(a) });
        v.push_back({ {r * std::cos(a2), y, r * std::sin(a2)}, W, uvFromA(a2) });
    }
    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeSphereUV(float radius, int stacks = 24, int slices = 36) {
    stacks = std::max(3, stacks);
    slices = std::max(3, slices);

    std::vector<TexVertex> verts;
    verts.reserve(stacks * slices * 6);
    glm::vec3 W(1, 1, 1);

    for (int i = 0; i < stacks; ++i) {
        float v0 = float(i) / stacks, v1 = float(i + 1) / stacks;
        float p0 = v0 * glm::pi<float>(), p1 = v1 * glm::pi<float>();

        for (int j = 0; j < slices; ++j) {
            float u0 = float(j) / slices, u1 = float(j + 1) / slices;
            float t0 = u0 * glm::two_pi<float>(), t1 = u1 * glm::two_pi<float>();

            auto P = [&](float p, float t) {
                return glm::vec3(radius * std::sin(p) * std::cos(t), radius * std::cos(p), radius * std::sin(p) * std::sin(t));
                };

            glm::vec3 p00 = P(p0, t0), p10 = P(p0, t1), p11 = P(p1, t1), p01 = P(p1, t0);
            glm::vec2 uv00(u0, 1.0f - v0), uv10(u1, 1.0f - v0), uv11(u1, 1.0f - v1), uv01(u0, 1.0f - v1);

            verts.push_back({ p00, W, uv00 });
            verts.push_back({ p10, W, uv10 });
            verts.push_back({ p11, W, uv11 });
            verts.push_back({ p00, W, uv00 });
            verts.push_back({ p11, W, uv11 });
            verts.push_back({ p01, W, uv01 });
        }
    }
    return makeTexMesh(verts, GL_TRIANGLES);
}

static TexMesh makeHemisphereUV(float R, int stacks = 36, int slices = 60) {
    stacks = std::max(3, stacks);
    slices = std::max(3, slices);

    std::vector<TexVertex> v;
    v.reserve(stacks * slices * 3);
    glm::vec3 W(1, 1, 1);

    for (int i = 0; i < stacks / 2; ++i) {
        float v0 = float(i) / stacks, v1 = float(i + 1) / stacks;
        float p0 = v0 * glm::pi<float>(), p1 = v1 * glm::pi<float>();

        for (int j = 0; j < slices; ++j) {
            float u0 = float(j) / slices, u1 = float(j + 1) / slices;
            float t0 = u0 * glm::two_pi<float>(), t1 = u1 * glm::two_pi<float>();

            auto P = [&](float p, float t) {
                return glm::vec3(R * std::sin(p) * std::cos(t), R * std::cos(p), R * std::sin(p) * std::sin(t));
                };

            glm::vec3 p00 = P(p0, t0), p10 = P(p0, t1), p11 = P(p1, t1), p01 = P(p1, t0);
            glm::vec2 uv00(u0, 1 - v0), uv10(u1, 1 - v0), uv11(u1, 1 - v1), uv01(u0, 1 - v1);

            v.push_back({ p00, W, uv00 });
            v.push_back({ p10, W, uv10 });
            v.push_back({ p11, W, uv11 });
            v.push_back({ p00, W, uv00 });
            v.push_back({ p11, W, uv11 });
            v.push_back({ p01, W, uv01 });
        }
    }
    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeCylinderSideUV_Planar(float r, float y0, float y1, int seg, float tilesU, float tilesV, char axis = 'X', float seamAngle = glm::pi<float>()) {
    seg = std::max(3, seg);
    std::vector<TexVertex> v;
    v.reserve(seg * 6);
    glm::vec3 W(1, 1, 1);

    float h = y1 - y0;
    float invHalf = 1.0f / (2.0f * r);

    auto UV = [&](const glm::vec3& p) -> glm::vec2 {
        float uCoord = (axis == 'Z' ? p.z : p.x) * invHalf + 0.5f;
        float vCoord = (p.y - y0) / h;
        return { uCoord * tilesU, vCoord * tilesV };
        };

    for (int i = 0; i < seg; ++i) {
        float t0 = (float)i / seg, t1 = (float)(i + 1) / seg;
        float a0 = t0 * glm::two_pi<float>() + seamAngle, a1 = t1 * glm::two_pi<float>() + seamAngle;

        glm::vec3 p00(r * std::cos(a0), y0, r * std::sin(a0));
        glm::vec3 p10(r * std::cos(a1), y0, r * std::sin(a1));
        glm::vec3 p11(r * std::cos(a1), y1, r * std::sin(a1));
        glm::vec3 p01(r * std::cos(a0), y1, r * std::sin(a0));

        glm::vec2 uv00(t0 * tilesU, 0.0f), uv10(t1 * tilesU, 0.0f), uv11(t1 * tilesU, tilesV), uv01(t0 * tilesU, tilesV);

        v.push_back({ p00, W, uv00 });
        v.push_back({ p10, W, uv10 });
        v.push_back({ p11, W, uv11 });
        v.push_back({ p00, W, uv00 });
        v.push_back({ p11, W, uv11 });
        v.push_back({ p01, W, uv01 });
    }
    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeFrustumSideUV(float r0, float r1, float y0, float y1, int seg, float tilesU = 1.0f, float tilesV = 1.0f, float seamAngle = glm::pi<float>()) {
    seg = std::max(3, seg);
    std::vector<TexVertex> v;
    v.reserve(seg * 6);
    glm::vec3 W(1, 1, 1);

    for (int i = 0; i < seg; ++i) {
        float t0 = (float)i / seg, t1 = (float)(i + 1) / seg;
        float a0 = t0 * glm::two_pi<float>() + seamAngle, a1 = t1 * glm::two_pi<float>() + seamAngle;

        glm::vec3 p00(r0 * std::cos(a0), y0, r0 * std::sin(a0));
        glm::vec3 p10(r0 * std::cos(a1), y0, r0 * std::sin(a1));
        glm::vec3 p11(r1 * std::cos(a1), y1, r1 * std::sin(a1));
        glm::vec3 p01(r1 * std::cos(a0), y1, r1 * std::sin(a0));

        glm::vec2 uv00(t0 * tilesU, 0.0f), uv10(t1 * tilesU, 0.0f), uv11(t1 * tilesU, tilesV), uv01(t0 * tilesU, tilesV);

        v.push_back({ p00, W, uv00 });
        v.push_back({ p10, W, uv10 });
        v.push_back({ p11, W, uv11 });
        v.push_back({ p00, W, uv00 });
        v.push_back({ p11, W, uv11 });
        v.push_back({ p01, W, uv01 });
    }
    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeBoxUV(float w, float h, float d) {
    float x = w * 0.5f, y = h * 0.5f, z = d * 0.5f;
    glm::vec3 W(1, 1, 1);

    auto q = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) -> std::array<TexVertex, 6> {
        return {
            TexVertex{a, W, {0,0}}, TexVertex{b, W, {1,0}}, TexVertex{c, W, {1,1}},
            TexVertex{a, W, {0,0}}, TexVertex{c, W, {1,1}}, TexVertex{d, W, {0,1}}
        };
        };

    std::vector<TexVertex> v;
    v.reserve(36);

    { auto f = q({ x,-y,-z }, { x,-y, z }, { x, y, z }, { x, y,-z }); v.insert(v.end(), f.begin(), f.end()); }
    { auto f = q({ -x,-y, z }, { -x,-y,-z }, { -x, y,-z }, { -x, y, z }); v.insert(v.end(), f.begin(), f.end()); }
    { auto f = q({ -x, y,-z }, { x, y,-z }, { x, y, z }, { -x, y, z }); v.insert(v.end(), f.begin(), f.end()); }
    { auto f = q({ -x,-y, z }, { x,-y, z }, { x,-y,-z }, { -x,-y,-z }); v.insert(v.end(), f.begin(), f.end()); }
    { auto f = q({ -x,-y, z }, { -x, y, z }, { x, y, z }, { x,-y, z }); v.insert(v.end(), f.begin(), f.end()); }
    { auto f = q({ x,-y,-z }, { x, y,-z }, { -x, y,-z }, { -x,-y,-z }); v.insert(v.end(), f.begin(), f.end()); }

    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeQuadXY(float w, float h) {
    float x = w * 0.5f, y = h * 0.5f;
    glm::vec3 W(1, 1, 1);

    std::vector<TexVertex> v = {
        { {-x,-y, 0}, W, {0,0} }, { { x,-y, 0}, W, {1,0} }, { { x, y, 0}, W, {1,1} },
        { {-x,-y, 0}, W, {0,0} }, { { x, y, 0}, W, {1,1} }, { {-x, y, 0}, W, {0,1} }
    };
    return makeTexMesh(v, GL_TRIANGLES);
}

static TexMesh makeRingFaceUV(float rInner, float rOuter, float y, int seg, float uScale = 1.0f, float vScale = 1.0f, float angleOffsetDeg = 0.0f) {
    seg = std::max(3, seg);
    std::vector<TexVertex> v;
    v.reserve(seg * 6);
    glm::vec3 W(1, 1, 1);
    float ao = glm::radians(angleOffsetDeg);

    auto uv = [&](float r, float a) {
        float k = r / rOuter;
        return glm::vec2(.5f + .5f * k * std::cos(a + ao), .5f + .5f * k * std::sin(a + ao)) * glm::vec2(uScale, vScale);
        };

    for (int i = 0; i < seg; ++i) {
        float a0 = (float)i * glm::two_pi<float>() / seg;
        float a1 = (float)(i + 1) * glm::two_pi<float>() / seg;

        glm::vec3 o0(rOuter * std::cos(a0), y, rOuter * std::sin(a0));
        glm::vec3 o1(rOuter * std::cos(a1), y, rOuter * std::sin(a1));
        glm::vec3 i0(rInner * std::cos(a0), y, rInner * std::sin(a0));
        glm::vec3 i1(rInner * std::cos(a1), y, rInner * std::sin(a1));

        v.push_back({ o0, W, uv(rOuter, a0) });
        v.push_back({ o1, W, uv(rOuter, a1) });
        v.push_back({ i1, W, uv(rInner, a1) });
        v.push_back({ o0, W, uv(rOuter, a0) });
        v.push_back({ i1, W, uv(rInner, a1) });
        v.push_back({ i0, W, uv(rInner, a0) });
    }
    return makeTexMesh(v, GL_TRIANGLES);
}

// Funciones auxiliares para Karen
static float repsSnap(float span, float tileMeters) {
    float v = span / tileMeters;
    return glm::max(1.0f, std::round(v));
}

static TexMesh makeBoxUVTiled(float sx, float sy, float sz, glm::vec2 tilesFront, glm::vec2 tilesSide, glm::vec2 tilesTop) {
    float x = sx * 0.5f, y = sy * 0.5f, z = sz * 0.5f;
    glm::vec3 W(1, 1, 1);

    auto Q = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float uRep, float vRep) {
        return std::array<TexVertex, 6>{
            TexVertex{ a,W,{0,0} }, TexVertex{ b,W,{uRep,0} }, TexVertex{ c,W,{uRep,vRep} },
                TexVertex{ a,W,{0,0} }, TexVertex{ c,W,{uRep,vRep} }, TexVertex{ d,W,{0,vRep} }
        };
        };

    std::vector<TexVertex> v;

    auto F = Q({ -x,-y, z }, { x,-y, z }, { x, y, z }, { -x, y, z }, tilesFront.x, tilesFront.y);
    auto B = Q({ x,-y,-z }, { -x,-y,-z }, { -x, y,-z }, { x, y,-z }, tilesFront.x, tilesFront.y);
    auto R = Q({ x,-y, z }, { x,-y,-z }, { x, y,-z }, { x, y, z }, tilesSide.x, tilesSide.y);
    auto L = Q({ -x,-y,-z }, { -x,-y, z }, { -x, y, z }, { -x, y,-z }, tilesSide.x, tilesSide.y);
    auto U = Q({ -x, y, z }, { x, y, z }, { x, y,-z }, { -x, y,-z }, tilesTop.x, tilesTop.y);
    auto D = Q({ -x,-y,-z }, { x,-y,-z }, { x,-y, z }, { -x,-y, z }, tilesTop.x, tilesTop.y);

    v.insert(v.end(), F.begin(), F.end());
    v.insert(v.end(), B.begin(), B.end());
    v.insert(v.end(), R.begin(), R.end());
    v.insert(v.end(), L.begin(), L.end());
    v.insert(v.end(), U.begin(), U.end());
    v.insert(v.end(), D.begin(), D.end());

    TexMesh m;
    m.count = (GLsizei)v.size();
    m.primitive = GL_TRIANGLES;

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);

    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(TexVertex), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, c));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, uv));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return m;
}

static std::array<TexVertex, 6> quad(glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d) {
    return {
        TexVertex{a,{1,1,1},{0,0}}, TexVertex{b,{1,1,1},{1,0}}, TexVertex{c,{1,1,1},{1,1}},
        TexVertex{a,{1,1,1},{0,0}}, TexVertex{c,{1,1,1},{1,1}}, TexVertex{d,{1,1,1},{0,1}}
    };
}

static void transformQuadUV(std::array<TexVertex, 6>& q, float rotDeg, float scaleU, float scaleV) {
    float a = glm::radians(rotDeg), ca = std::cos(a), sa = std::sin(a);
    for (auto& v : q) {
        glm::vec2 uv = v.uv - glm::vec2(0.5f);
        uv.x *= scaleU;
        uv.y *= scaleV;
        glm::vec2 r(uv.x * ca - uv.y * sa, uv.x * sa + uv.y * ca);
        v.uv = r + glm::vec2(0.5f);
    }
}

static TexMesh makeTwoQuads(const std::array<TexVertex, 6>& q1, const std::array<TexVertex, 6>& q2) {
    std::vector<TexVertex> v;
    v.insert(v.end(), q1.begin(), q1.end());
    v.insert(v.end(), q2.begin(), q2.end());

    TexMesh m;
    m.count = (GLsizei)v.size();
    m.primitive = GL_TRIANGLES;

    glGenVertexArrays(1, &m.vao);
    glGenBuffers(1, &m.vbo);

    glBindVertexArray(m.vao);
    glBindBuffer(GL_ARRAY_BUFFER, m.vbo);
    glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(TexVertex), v.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, p));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, c));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (GLvoid*)offsetof(TexVertex, uv));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
    return m;
}

// Dibuja objeto con color sólido
static void drawColored(Shader& sh, const MeshSimple& m, const glm::mat4& M, const glm::vec3& color) {
    sh.Use();
    glUniformMatrix4fv(glGetUniformLocation(sh.Program, "model"), 1, GL_FALSE, glm::value_ptr(M));
    glUniform3fv(glGetUniformLocation(sh.Program, "color"), 1, glm::value_ptr(color));
    drawMesh(m);
}

// Estructura para mallas cargadas con Assimp
struct SimpleMeshAssimp {
    GLuint vao = 0, vbo = 0, ebo = 0;
    GLsizei indexCount = 0;
    GLuint diffuseTex = 0;
};

// Carga textura desde archivo
static GLuint loadTextureFromFile(const std::string& filename, const std::string& directory) {
    std::string path = directory.empty() ? filename : (directory + "/" + filename);
    for (char& c : path) if (c == '\\') c = '/';
    return loadTexture2DWithWrap(path.c_str(), GL_REPEAT, GL_REPEAT, true);
}

// Modelo OBJ cargado con Assimp
struct ObjModel {
    std::vector<SimpleMeshAssimp> meshes;
    std::string directory;
    GLuint whiteTex = 0;

    void load(const std::string& path) {
        if (!whiteTex) whiteTex = makeSolidTexRGBA(255, 255, 255, 255);

        Assimp::Importer importer;
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_CalcTangentSpace |
            aiProcess_FlipUVs |
            aiProcess_JoinIdenticalVertices);

        if (!scene || !scene->mRootNode) {
            std::cerr << "ASSIMP error: " << importer.GetErrorString() << "\n";
            return;
        }

        size_t slash = path.find_last_of("/\\");
        directory = (slash == std::string::npos) ? "" : path.substr(0, slash);
        processNode(scene->mRootNode, scene);
    }

    void processNode(aiNode* node, const aiScene* scene) {
        for (unsigned i = 0; i < node->mNumMeshes; ++i) {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene));
        }
        for (unsigned i = 0; i < node->mNumChildren; ++i)
            processNode(node->mChildren[i], scene);
    }

    SimpleMeshAssimp processMesh(aiMesh* mesh, const aiScene* scene) {
        std::vector<float> interleaved;
        interleaved.reserve(mesh->mNumVertices * 5);

        for (unsigned i = 0; i < mesh->mNumVertices; ++i) {
            aiVector3D p = mesh->mVertices[i];
            interleaved.push_back(p.x);
            interleaved.push_back(p.y);
            interleaved.push_back(p.z);

            aiVector3D t = mesh->HasTextureCoords(0) ? mesh->mTextureCoords[0][i] : aiVector3D(0, 0, 0);
            interleaved.push_back(t.x);
            interleaved.push_back(1.0f - t.y);
        }

        std::vector<unsigned> indices;
        indices.reserve(mesh->mNumFaces * 3);

        for (unsigned i = 0; i < mesh->mNumFaces; ++i) {
            const aiFace& f = mesh->mFaces[i];
            if (f.mNumIndices != 3) continue;
            indices.push_back(f.mIndices[0]);
            indices.push_back(f.mIndices[1]);
            indices.push_back(f.mIndices[2]);
        }

        SimpleMeshAssimp out;
        glGenVertexArrays(1, &out.vao);
        glGenBuffers(1, &out.vbo);
        glGenBuffers(1, &out.ebo);

        glBindVertexArray(out.vao);
        glBindBuffer(GL_ARRAY_BUFFER, out.vbo);
        glBufferData(GL_ARRAY_BUFFER, interleaved.size() * sizeof(float), interleaved.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, out.ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
        out.indexCount = (GLsizei)indices.size();
        out.diffuseTex = whiteTex;

        if (mesh->mMaterialIndex >= 0) {
            aiMaterial* mat = scene->mMaterials[mesh->mMaterialIndex];
            if (mat->GetTextureCount(aiTextureType_DIFFUSE) > 0) {
                aiString str;
                mat->GetTexture(aiTextureType_DIFFUSE, 0, &str);
                out.diffuseTex = loadTextureFromFile(str.C_Str(), directory);
                if (!out.diffuseTex) out.diffuseTex = whiteTex;
            }
        }
        return out;
    }

    void draw(Shader& texSh, const glm::mat4& M) {
        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "model"), 1, GL_FALSE, glm::value_ptr(M));

        for (auto& m : meshes) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, m.diffuseTex ? m.diffuseTex : whiteTex);
            glUniform1i(glGetUniformLocation(texSh.Program, "ourTexture"), 0);
            glBindVertexArray(m.vao);
            glDrawElements(GL_TRIANGLES, m.indexCount, GL_UNSIGNED_INT, 0);
        }
        glBindVertexArray(0);
    }
};

// Escena base con cielo y terreno
struct EscenaBase {
    TexMesh sandDiskUV, skySphere, moonQuad;
    GLuint texArena = 0, texCielo = 0;
    GLuint texMoon = 0;
    GLuint texOverlayBlue = 0;
    float R_sky = 18.0f, R_sand = 15.0f;
    float sandTilesU = 12.0f, sandTilesV = 12.0f;

    bool night = false;
    float overlayAlpha = 0.18f;

    void build() {
        texArena = loadTexture2D("Models/texturas_modelos_creados/arena.png");
        texCielo = loadTexture2DWithWrap("Models/texturas_modelos_creados/cielo_transp.png", GL_REPEAT, GL_REPEAT);
        sandDiskUV = makeDiskUV(R_sand, 0.0f, 192, sandTilesU, sandTilesV, 0.0f);
        skySphere = makeSphereUV(R_sky, 32, 48);

        texMoon = makeRadialDiscTexture(512, 0.80f, 0.12f, glm::vec3(1.0f), 1.0f);
        moonQuad = makeQuadXY(3.5f, 3.5f);

        texOverlayBlue = makeSolidTexRGBA(255, 255, 255, (unsigned char)(overlayAlpha * 255.0f));
    }

    void drawMoonBillboard(Shader& texSh, const glm::mat4& V, const glm::vec3& camPos) {
        glm::vec3 dir = glm::normalize(glm::vec3(-0.6f, 0.45f, -0.2f));
        glm::vec3 moonWorld = camPos + dir * (R_sky * 0.92f);

        glm::mat4 invV = glm::inverse(V);
        glm::vec3 right(invV[0][0], invV[1][0], invV[2][0]);
        glm::vec3 up(invV[0][1], invV[1][1], invV[2][1]);

        glm::mat4 M(1.0f);
        M[0] = glm::vec4(right, 0.0f);
        M[1] = glm::vec4(up, 0.0f);
        M[2] = glm::vec4(glm::normalize(glm::cross(right, up)), 0.0f);
        M[3] = glm::vec4(moonWorld, 1.0f);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexMesh(texSh, moonQuad, M, texMoon);
        glDisable(GL_BLEND);
    }

    void drawAmbientOverlay(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        static TexMesh screenQuad = makeQuadXY(1.0f, 1.0f);
        glm::mat4 invV = glm::inverse(V);
        glm::vec3 camPos(invV[3]);
        glm::vec3 forward(-invV[2][0], -invV[2][1], -invV[2][2]);
        glm::vec3 right(invV[0][0], invV[0][1], invV[0][2]);
        glm::vec3 up(invV[1][0], invV[1][1], invV[1][2]);

        float fovy = glm::radians(camera.GetZoom());
        float d = 1.2f;
        float h = 2.0f * d * std::tan(fovy * 0.5f);
        float aspect = (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT;
        float w = h * aspect;

        glm::mat4 M(1.0f);
        M[0] = glm::vec4(right * (w * 0.5f), 0.0f);
        M[1] = glm::vec4(up * (h * 0.5f), 0.0f);
        M[2] = glm::vec4(glm::normalize(glm::cross(right, up)), 0.0f);
        M[3] = glm::vec4(camPos + forward * d, 1.0f);

        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexMesh(texSh, screenQuad, M, texOverlayBlue);
        glDisable(GL_BLEND);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        glm::mat4 invV = glm::inverse(V);
        glm::vec3 camPos(invV[3].x, invV[3].y, invV[3].z);
        glm::mat4 Msky = glm::translate(glm::mat4(1.0f), camPos);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);

        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        drawTexMesh(texSh, skySphere, Msky, texCielo);

        if (night) {
            drawMoonBillboard(texSh, V, camPos);
        }

        if (cullWas) glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);

        texSh.Use();
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));
        drawTexMesh(texSh, sandDiskUV, glm::mat4(1.0f), texArena);

        if (night) {
            drawAmbientOverlay(texSh, V, P);
        }
    }
};

// Antena en la casa de Patricio
struct AntenaPatricio {
    glm::vec3 basePos = glm::vec3(0, 0, 0);

    float posteR = 0.015f;
    float posteH = 0.25f;
    float brazoLen = 0.12f;
    float brazoR = 0.010f;

    float anguloBrazo1 = 0.0f;
    float anguloBrazo2 = 90.0f;
    float anguloBrazo3 = 180.0f;
    float anguloBrazo4 = 270.0f;

    TexMesh posteVertical;
    TexMesh brazoHorizontal;
    GLuint texWood = 0;

    void build() {
        texWood = loadTexture2D("Models/texturas_modelos_creados/oro.png");
        posteVertical = makeCylinderSideUV_Planar(posteR, 0.0f, posteH, 16, 1.0f, 2.0f);
        brazoHorizontal = makeCylinderSideUV_Planar(brazoR, -brazoLen * 0.5f, brazoLen * 0.5f, 12, 1.0f, 1.0f, 'X');
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P, const glm::mat4& parentM) {
        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 Mposte = parentM * glm::translate(glm::mat4(1.0f), basePos);
        drawTexMesh(texSh, posteVertical, Mposte, texWood);

        glm::vec3 topLocal = basePos + glm::vec3(0, posteH, 0);
        float angulos[] = { anguloBrazo1, anguloBrazo2, anguloBrazo3, anguloBrazo4 };

        for (int i = 0; i < 4; i++) {
            glm::mat4 Mbrazo = parentM * glm::translate(glm::mat4(1.0f), topLocal);
            Mbrazo = glm::rotate(Mbrazo, glm::radians(angulos[i]), glm::vec3(0, 1, 0));
            Mbrazo = glm::rotate(Mbrazo, glm::half_pi<float>(), glm::vec3(0, 0, 1));
            drawTexMesh(texSh, brazoHorizontal, Mbrazo, texWood);
        }
    }
};

// Casa de Patricio (roca con bisagra y antena)
struct CasaPatricio {
    float R = 1.35f;
    glm::vec3 pos{ -8.0f, 0.0f, 0.0f };
    float rockAngle = 0.0f, targetAngle = 0.0f;
    float maxAngle = glm::radians(85.0f);
    float openSpeed = glm::radians(120.0f);

    TexMesh rockHemisphere, hingeBasePlate, hingeBarrel, hingeEar, shadowDisk;
    GLuint texRock = 0, texGold = 0, texShadow = 0;

    float hingePlateW = 0.40f, hingePlateD = 0.14f, hingePlateH = 0.04f;
    float hingeBarrelR = 0.035f, hingeBarrelLen = 0.42f;
    float hingeEarW = 0.14f, hingeEarH = 0.09f, hingeEarD = 0.10f;

    AntenaPatricio antena;

    void build() {
        texRock = loadTexture2D("Models/texturas_modelos_creados/piedra_cafe.png");
        texGold = loadTexture2D("Models/texturas_modelos_creados/oro.png");
        texShadow = makeSolidTexRGBA(0, 0, 0, 90);

        rockHemisphere = makeHemisphereUV(R, 36, 60);
        hingeBasePlate = makeBoxUV(hingePlateW, hingePlateH, hingePlateD);
        hingeEar = makeBoxUV(hingeEarW, hingeEarH, hingeEarD);
        hingeBarrel = makeCylinderSideUV_Planar(hingeBarrelR, -hingeBarrelLen * 0.5f, +hingeBarrelLen * 0.5f, 64, 1.0f, 1.0f, 'X', 0.0f);
        shadowDisk = makeDiskUV(R * 0.85f, 0.001f, 96, 1.0f, 1.0f, 0.0f);

        antena.build();
        antena.basePos = glm::vec3(0, R, 0);
    }

    void toggleOpen() {
        targetAngle = (targetAngle < 0.5f * maxAngle) ? maxAngle : 0.0f;
    }

    void update(float dt) {
        float diff = targetAngle - rockAngle;
        float step = openSpeed * dt;
        if (std::fabs(diff) <= step) rockAngle = targetAngle;
        else rockAngle += (diff > 0 ? step : -step);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glm::vec3 pivot(0.0f, 0.0f, -R);

        // Sombra
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glm::mat4 Mshadow = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, 0.0f, -0.08f));
        drawTexMesh(texSh, shadowDisk, Mshadow, texShadow);
        glDisable(GL_BLEND);

        // Matriz de la roca
        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::translate(M, pivot);
        M = glm::rotate(M, -rockAngle, glm::vec3(1, 0, 0));
        M = glm::translate(M, -pivot);

        // Roca
        GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);
        drawTexMesh(texSh, rockHemisphere, M, texRock);
        if (cullWas) glEnable(GL_CULL_FACE);

        // Bisagra base
        glm::vec3 hingeWorld = pos + pivot + glm::vec3(0.0f, hingePlateH * 0.5f, 0.0f);
        glm::mat4 Mbase = glm::translate(glm::mat4(1.0f), hingeWorld);
        drawTexMesh(texSh, hingeBasePlate, Mbase, texGold);

        glm::mat4 Mbarrel = glm::translate(glm::mat4(1.0f),
            hingeWorld + glm::vec3(0.0f, hingePlateH * 0.5f + hingeEarH * 0.5f, 0.0f));
        Mbarrel = glm::rotate(Mbarrel, glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawTexMesh(texSh, hingeBarrel, Mbarrel, texGold);

        // Oreja de bisagra
        glm::mat4 Mear = M;
        Mear = glm::translate(Mear, pivot + glm::vec3(0.0f, hingePlateH + hingeEarH * 0.5f, 0.0f));
        drawTexMesh(texSh, hingeEar, Mear, texGold);

        // Antena
        antena.draw(texSh, V, P, M);
    }
};

// Sofá en la casa de Patricio
struct Sofa {
    glm::vec3 pos = glm::vec3(-0.05f, 0.0f, 0.0f);
    float yawDeg = 0.0f;
    float scale = 1.0f;

    float seatW = 1.20f;
    float seatH = 0.32f;
    float seatD = 0.70f;
    float backW = 1.10f;
    float backH = 0.60f;
    float backD = 0.16f;
    float armW = 0.26f;
    float armH = 0.48f;
    float armD = 0.68f;
    float frontRollR = 0.18f;
    float frontRollLen = 1.05f;

    TexMesh seatBox, backBox, armBox, frontRollCyl;
    GLuint texSofa = 0;
    GLuint texBack = 0;

    void build() {
        texSofa = loadTexture2D("Models/texturas_modelos_creados/piel_verde.png");
        texBack = loadTexture2D("Models/texturas_modelos_creados/piel_respaldo.png");

        seatBox = makeBoxUV(seatW, seatH, seatD);
        backBox = makeBoxUV(backW, backH, backD);
        armBox = makeBoxUV(armW, armH, armD);
        frontRollCyl = makeCylinderSideUV_Planar(frontRollR, -frontRollLen * 0.5f, +frontRollLen * 0.5f, 48, 1.0f, 1.0f, 'X');
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::rotate(M, glm::radians(yawDeg), glm::vec3(0, 1, 0));
        M = glm::scale(M, glm::vec3(scale));

        // Asiento
        glm::mat4 Mseat = glm::translate(M, glm::vec3(0.0f, seatH * 0.5f, 0.0f));
        drawTexMesh(texSh, seatBox, Mseat, texSofa);

        // Respaldo
        glm::mat4 Mback = glm::translate(M, glm::vec3(0.0f, seatH + backH * 0.5f, -seatD * 0.5f + backD * 0.5f - 0.02f));
        Mback = glm::rotate(Mback, glm::radians(-6.0f), glm::vec3(1, 0, 0));
        drawTexMesh(texSh, backBox, Mback, texBack);

        // Brazos
        float armYOffset = armH * 0.5f;
        float xOffset = seatW * 0.5f + armW * 0.5f;

        glm::mat4 Mleft = glm::translate(M, glm::vec3(-xOffset, armYOffset, -seatD * 0.03f));
        glm::mat4 Mright = glm::translate(M, glm::vec3(+xOffset, armYOffset, -seatD * 0.03f));

        drawTexMesh(texSh, armBox, Mleft, texSofa);
        drawTexMesh(texSh, armBox, Mright, texSofa);

        // Rodillo frontal
        glm::mat4 Mroll = glm::translate(M, glm::vec3(0.0f, frontRollR * 0.9f, seatD * 0.5f - frontRollR * 0.7f));
        Mroll = glm::rotate(Mroll, glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawTexMesh(texSh, frontRollCyl, Mroll, texSofa);
    }
};

// Televisión en la casa de Patricio
struct Television {
    const float ratioW = 233.0f;
    const float ratioH = 216.0f;

    float screenW = 0.36f;
    float screenH;
    float bodyBezel = 0.03f;
    float bodyDepth = 0.28f;
    float baseH = 0.05f;
    float baseWScale = 0.6f;
    float baseD = 0.10f;

    glm::vec3 pos = glm::vec3(0.9f, 0.35f, -0.5f);
    float yawDeg = 0.0f;

    TexMesh bodyBox, screenQuad, baseBox;
    GLuint texMetal = 0, texMeme = 0;

    Television() {
        screenH = screenW * (ratioH / ratioW);
    }

    void build() {
        float bodyW = screenW + 2.0f * bodyBezel;
        float bodyH = screenH + 2.0f * bodyBezel;

        bodyBox = makeBoxUV(bodyW, bodyH, bodyDepth);
        screenQuad = makeQuadXY(screenW, screenH);
        baseBox = makeBoxUV(bodyW * baseWScale, baseH, baseD);

        texMetal = loadTexture2D("Models/texturas_modelos_creados/metal_azul.png");
        texMeme = loadTexture2DWithWrap("Models/texturas_modelos_creados/meme_tele.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, true);
    }

    void faceToward(const glm::vec3& target) {
        yawDeg = glm::degrees(std::atan2(target.x - pos.x, target.z - pos.z));
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::rotate(M, glm::radians(yawDeg), glm::vec3(0, 1, 0));

        drawTexMesh(texSh, bodyBox, M, texMetal);

        glm::mat4 Mscreen = glm::translate(M, glm::vec3(0, 0, bodyDepth * 0.5f + 0.002f));
        drawTexMesh(texSh, screenQuad, Mscreen, texMeme);

        float bodyH = screenH + 2.0f * bodyBezel;
        glm::mat4 Mbase = glm::translate(M, glm::vec3(0, -bodyH * 0.5f - baseH * 0.5f, 0.0f));
        drawTexMesh(texSh, baseBox, Mbase, texMetal);
    }
};

// Lámpara animada en la casa de Patricio
struct Lampara {
    glm::vec3 pos = glm::vec3(0.45f, 0.0f, 0.05f);
    float yawDeg = 0.0f;

    float baseR = 0.12f;
    float baseH = 0.03f;
    float posteR = 0.015f;
    float posteH = 0.36f;
    float shadeR0 = 0.08f;
    float shadeR1 = 0.16f;
    float shadeH = 0.13f;
    float shadeDrop = 0.04f;

    bool on = false;
    float intensity = 0.0f;
    float speed = 2.0f;

    TexMesh baseDisk, baseCyl, postCyl, shadeSide, shadeTop;
    TexMesh haloDiskInner, haloDiskOuter;
    GLuint texMetal = 0, texGold = 0;
    GLuint texHaloStrong = 0, texHaloSoft = 0;

    void build() {
        texMetal = loadTexture2D("Models/texturas_modelos_creados/metal_gris.png");
        texGold = loadTexture2D("Models/texturas_modelos_creados/oro.png");
        texHaloStrong = makeSolidTexRGBA(255, 235, 90, 210);
        texHaloSoft = makeSolidTexRGBA(255, 235, 90, 70);

        baseDisk = makeDiskUV(baseR, 0.0f, 64);
        baseCyl = makeCylinderSideUV_Planar(baseR * 0.9f, 0.0f, baseH, 48, 1.0f, 1.0f);
        postCyl = makeCylinderSideUV_Planar(posteR, baseH, baseH + posteH, 36, 1.0f, 1.0f);
        shadeSide = makeFrustumSideUV(shadeR1, shadeR0, baseH + posteH - shadeDrop, baseH + posteH + shadeH - shadeDrop, 64, 1.0f, 1.0f);
        shadeTop = makeDiskUV(shadeR0, baseH + posteH + shadeH - shadeDrop, 48);
        haloDiskInner = makeDiskUV(shadeR1 * 1.1f, 0.0015f, 64);
        haloDiskOuter = makeDiskUV(shadeR1 * 2.0f, 0.0010f, 64);
    }

    void toggle() {
        on = !on;
    }

    void update(float dt) {
        float target = on ? 1.0f : 0.0f;
        float step = speed * dt;
        if (std::fabs(target - intensity) <= step) intensity = target;
        else intensity += (target > intensity ? step : -step);
        intensity = glm::clamp(intensity, 0.0f, 1.0f);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        GLint locV = glGetUniformLocation(texSh.Program, "view");
        GLint locP = glGetUniformLocation(texSh.Program, "projection");
        if (locV >= 0) glUniformMatrix4fv(locV, 1, GL_FALSE, glm::value_ptr(V));
        if (locP >= 0) glUniformMatrix4fv(locP, 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::rotate(M, glm::radians(yawDeg), glm::vec3(0, 1, 0));

        drawTexMesh(texSh, baseDisk, M, texMetal);
        drawTexMesh(texSh, baseCyl, M, texMetal);
        drawTexMesh(texSh, postCyl, M, texMetal);

        float wobble = glm::radians(4.0f) * intensity * std::sin((float)glfwGetTime() * 3.2f);
        glm::mat4 Mshade = glm::rotate(M, wobble, glm::vec3(1, 0, 0));

        drawTexMesh(texSh, shadeSide, Mshade, texGold);
        drawTexMesh(texSh, shadeTop, Mshade, texGold);

        if (intensity > 0.001f) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            drawTexMesh(texSh, haloDiskOuter, glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 0.002f, 0)), texHaloSoft);
            drawTexMesh(texSh, haloDiskInner, glm::translate(glm::mat4(1.0f), pos + glm::vec3(0, 0.0022f, 0)), texHaloStrong);
            glDisable(GL_BLEND);
        }
    }
};

// Casa de Arenita (domo de cristal)
struct CasaArenita {
    TexMesh domeSphere, ringSide, sandDiskUV, grassDiskUV;
    TexMesh skySphere;
    float R_sky = 18.0f;

    GLuint texVidrio = 0, texMetal = 0, texPasto = 0, texCielo = 0, texArena = 0;

    ObjModel arbol;
    glm::vec3 arbolPos = glm::vec3(0.0f, 0.0f, 0.0f);
    float arbolScale = 0.07f, arbolYOffset = 0.0f;

    float R_cupula = 2.35f, H_anillo = 0.08f, R_anillo = 2.38f;
    glm::vec3 pos = glm::vec3(8.0f, 0.0f, 0.0f);
    float interiorScale = 2.0f;

    float sandTilesU = 6.0f, sandTilesV = 6.0f;
    float grassTilesU = 3.0f, grassTilesV = 3.0f;
    float grassBorderEps = 0.015f;

    void build() {
        texVidrio = loadTexture2DWithWrap("Models/texturas_modelos_creados/cristal_1.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
        texMetal = loadTexture2D("Models/texturas_modelos_creados/metal_azul.png");
        texPasto = loadTexture2D("Models/texturas_modelos_creados/pasto.png");
        texCielo = loadTexture2DWithWrap("Models/texturas_modelos_creados/cielo_transp.png", GL_REPEAT, GL_REPEAT);
        texArena = loadTexture2D("Models/texturas_modelos_creados/arena.png");

        sandDiskUV = makeDiskUV(R_cupula * 2.0f, 0.0f, 160, sandTilesU, sandTilesV, 0.0f);
        float grassRadius = R_anillo - grassBorderEps;
        grassDiskUV = makeDiskUV(grassRadius, 0.002f, 192, grassTilesU, grassTilesV, 0.0f);
        domeSphere = makeSphereUV(R_cupula, 28, 44);

        float tilesU = glm::max(4.0f, std::round(glm::two_pi<float>() * R_anillo / 0.18f));
        float tilesV = glm::max(1.0f, std::round(H_anillo / 0.06f));
        ringSide = makeCylinderSideUV_Planar(R_anillo, 0.0f, H_anillo, 160, tilesU, tilesV, 'X', glm::pi<float>());

        skySphere = makeSphereUV(R_sky, 32, 48);
        arbol.load("Models/Modelos externos/arbol/old_oak_tree.obj");
    }

    void drawSky(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        glm::mat4 invV = glm::inverse(V);
        glm::vec3 camPos(invV[3].x, invV[3].y, invV[3].z);
        glm::mat4 M = glm::translate(glm::mat4(1.0f), camPos);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);

        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));
        drawTexMesh(texSh, skySphere, M, texCielo);

        if (cullWas) glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void draw(Shader& texSh, Shader& colorSh, const glm::mat4& V, const glm::mat4& P, const glm::mat4& T = glm::mat4(1.0f)) {
        drawSky(texSh, V, P);

        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));
        colorSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(colorSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(colorSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 Mscaled = glm::scale(glm::translate(T, pos), glm::vec3(interiorScale));

        drawTexMesh(texSh, sandDiskUV, glm::translate(Mscaled, glm::vec3(0, 0.000f, 0)), texArena);
        drawTexMesh(texSh, grassDiskUV, glm::translate(Mscaled, glm::vec3(0, 0.001f, 0)), texPasto);

        {
            glm::mat4 M = glm::translate(Mscaled, arbolPos + glm::vec3(0.0f, arbolYOffset, 0.0f));
            M = glm::scale(M, glm::vec3(arbolScale));
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            arbol.draw(texSh, M);
            glDisable(GL_BLEND);
        }

        drawTexMesh(texSh, ringSide, Mscaled, texMetal);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);
        drawTexMesh(texSh, domeSphere, Mscaled, texVidrio);
        if (cullWas) glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};

// Muebles para picnic (mesa y bancas)
struct PicnicBench {
    TexMesh seat, leg, stretcher;
    float seatW = 0.90f, seatD = 0.28f, seatH = 0.035f;
    float legW = 0.07f, legH = 0.60f, legAngle = 18.0f;
    float stretcherW = 0.07f, stretcherH = 0.06f;
    GLuint woodTex = 0;

    void build(GLuint wood) {
        woodTex = wood;
        seat = makeBoxUV(seatW, seatH, seatD);
        leg = makeBoxUV(legW, legH, legW);
        stretcher = makeBoxUV(seatW * 0.70f, stretcherH, stretcherW);
    }

    void draw(Shader& sh, const glm::mat4& M) {
        const float yBase = 0.18f;
        const float rad = glm::radians(legAngle);
        const float seatY = yBase + 0.5f * legH * std::cos(rad) + seatH * 0.5f + 0.02f;

        drawTexMesh(sh, seat, glm::translate(M, glm::vec3(0.0f, seatY, 0.0f)), woodTex);

        float xOff = (seatD * 0.5f) - (legW * 0.5f) - 0.01f;

        glm::mat4 L = glm::translate(M, glm::vec3(xOff, yBase, 0.0f));
        L = glm::rotate(L, glm::radians(+legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, L, woodTex);

        glm::mat4 R = glm::translate(M, glm::vec3(-xOff, yBase, 0.0f));
        R = glm::rotate(R, glm::radians(-legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, R, woodTex);

        drawTexMesh(sh, stretcher, glm::translate(M, glm::vec3(0.0f, yBase + 0.05f, 0.0f)), woodTex);
    }
};

struct PicnicTable {
    TexMesh top, leg, stretcher;
    float topW = 1.40f, topD = 0.70f, topH = 0.045f;
    float legW = 0.09f, legH = 0.70f, legAngle = 18.0f;
    float stretcherW = 0.10f, stretcherH = 0.08f;
    GLuint woodTex = 0;

    void build(GLuint wood) {
        woodTex = wood;
        top = makeBoxUV(topD, topH, topW);
        leg = makeBoxUV(legW, legH, legW);
        stretcher = makeBoxUV(topW * 0.75f, stretcherH, stretcherW);
    }

    void draw(Shader& sh, const glm::mat4& M) {
        const float yBase = 0.20f;
        const float rad = glm::radians(legAngle);
        const float topY = yBase + 0.5f * legH * std::cos(rad) + topH * 0.5f + 0.03f;

        drawTexMesh(sh, top, glm::translate(M, glm::vec3(0.0f, topY, 0.0f)), woodTex);

        float xSide = (topD * 0.5f) - (legW * 0.5f) - 0.015f;
        float zPos = topW * 0.35f;

        glm::mat4 L1 = glm::translate(M, glm::vec3(xSide, yBase, -zPos));
        L1 = glm::rotate(L1, glm::radians(+legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, L1, woodTex);

        glm::mat4 R1 = glm::translate(M, glm::vec3(-xSide, yBase, -zPos));
        R1 = glm::rotate(R1, glm::radians(-legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, R1, woodTex);

        glm::mat4 L2 = glm::translate(M, glm::vec3(xSide, yBase, +zPos));
        L2 = glm::rotate(L2, glm::radians(+legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, L2, woodTex);

        glm::mat4 R2 = glm::translate(M, glm::vec3(-xSide, yBase, +zPos));
        R2 = glm::rotate(R2, glm::radians(-legAngle), glm::vec3(0, 0, 1));
        drawTexMesh(sh, leg, R2, woodTex);

        drawTexMesh(sh, stretcher, glm::translate(M, glm::vec3(0.0f, yBase + 0.10f, 0.0f)), woodTex);
    }
};

struct FurnitureSet {
    GLuint texWood = 0;
    PicnicTable table;
    PicnicBench bench;
    glm::vec3 tablePos = glm::vec3(8.0f, 0.0f, +2.60f);
    glm::vec3 benchPosA = glm::vec3(+8.42f, 0.0f, +2.60f);
    glm::vec3 benchPosB = glm::vec3(7.58f, 0.0f, +2.60f);
    float scale = 0.6f;

    void build() {
        texWood = loadTexture2D("Models/texturas_modelos_creados/madera_cafe.png");
        table.build(texWood);
        bench.build(texWood);
    }

    void draw(Shader& sh, const glm::mat4& V, const glm::mat4& P, const glm::mat4& T) {
        sh.Use();
        glUniformMatrix4fv(glGetUniformLocation(sh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(sh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 Mtable = glm::scale(glm::translate(T, tablePos), glm::vec3(scale));
        table.draw(sh, Mtable);

        glm::mat4 Mba = glm::scale(glm::rotate(glm::translate(T, benchPosA), glm::radians(90.0f), glm::vec3(0, 1, 0)), glm::vec3(scale));
        bench.draw(sh, Mba);

        glm::mat4 Mbb = glm::scale(glm::rotate(glm::translate(T, benchPosB), glm::radians(-90.0f), glm::vec3(0, 1, 0)), glm::vec3(scale));
        bench.draw(sh, Mbb);
    }
};

// Mantel para la mesa de picnic
struct TableCloth {
    TexMesh clothMesh;
    GLuint texCloth = 0;

    float tableWidthWorld = 0.42f;
    float tableDepthWorld = 0.84f;
    float hangOver = 0.06f;
    float dropHeight = 0.18f;
    float width = 0.42f + 2.0f * 0.06f;
    float depth = 0.84f + 2.0f * 0.06f;
    glm::vec3 pos = glm::vec3(8.0f, 0.37f, 2.60f);

    void build() {
        texCloth = loadTexture2DWithWrap("Models/texturas_modelos_creados/cuadricula_roja.png", GL_REPEAT, GL_REPEAT);

        if (!texCloth) {
            std::cerr << "No se pudo cargar la textura cuadricula_roja.png\n";
            texCloth = makeSolidTexRGBA(255, 0, 0, 255);
        }

        float w = width * 0.5f;
        float d = depth * 0.5f;
        float yTop = 0.0f;
        float yBottom = -dropHeight;
        const float cellSize = 0.12f;

        auto uvTop = [&](const glm::vec3& p) -> glm::vec2 {
            return glm::vec2((p.x / cellSize) + 4.0f, (p.z / cellSize) + 4.0f);
            };

        auto uvSideZ = [&](const glm::vec3& p) -> glm::vec2 {
            return glm::vec2((p.x / cellSize) + 4.0f, (-p.y / cellSize) + 4.0f);
            };

        auto uvSideX = [&](const glm::vec3& p) -> glm::vec2 {
            return glm::vec2((p.z / cellSize) + 4.0f, (-p.y / cellSize) + 4.0f);
            };

        glm::vec3 p0(-w, yTop, -d);
        glm::vec3 p1(w, yTop, -d);
        glm::vec3 p2(w, yTop, d);
        glm::vec3 p3(-w, yTop, d);
        glm::vec3 p0b(-w, yBottom, -d);
        glm::vec3 p1b(w, yBottom, -d);
        glm::vec3 p2b(w, yBottom, d);
        glm::vec3 p3b(-w, yBottom, d);

        std::vector<TexVertex> vertices;
        glm::vec3 W(1.0f);

        // Parte superior
        vertices.push_back({ p0, W, uvTop(p0) });
        vertices.push_back({ p1, W, uvTop(p1) });
        vertices.push_back({ p2, W, uvTop(p2) });
        vertices.push_back({ p0, W, uvTop(p0) });
        vertices.push_back({ p2, W, uvTop(p2) });
        vertices.push_back({ p3, W, uvTop(p3) });

        // Faldón frontal
        vertices.push_back({ p3,  W, uvSideZ(p3) });
        vertices.push_back({ p2,  W, uvSideZ(p2) });
        vertices.push_back({ p2b, W, uvSideZ(p2b) });
        vertices.push_back({ p3,  W, uvSideZ(p3) });
        vertices.push_back({ p2b, W, uvSideZ(p2b) });
        vertices.push_back({ p3b, W, uvSideZ(p3b) });

        // Faldón trasero
        vertices.push_back({ p1,  W, uvSideZ(p1) });
        vertices.push_back({ p0,  W, uvSideZ(p0) });
        vertices.push_back({ p0b, W, uvSideZ(p0b) });
        vertices.push_back({ p1,  W, uvSideZ(p1) });
        vertices.push_back({ p0b, W, uvSideZ(p0b) });
        vertices.push_back({ p1b, W, uvSideZ(p1b) });

        // Faldón derecho
        vertices.push_back({ p2,  W, uvSideX(p2) });
        vertices.push_back({ p1,  W, uvSideX(p1) });
        vertices.push_back({ p1b, W, uvSideX(p1b) });
        vertices.push_back({ p2,  W, uvSideX(p2) });
        vertices.push_back({ p1b, W, uvSideX(p1b) });
        vertices.push_back({ p2b, W, uvSideX(p2b) });

        // Faldón izquierdo
        vertices.push_back({ p0,  W, uvSideX(p0) });
        vertices.push_back({ p3,  W, uvSideX(p3) });
        vertices.push_back({ p3b, W, uvSideX(p3b) });
        vertices.push_back({ p0,  W, uvSideX(p0) });
        vertices.push_back({ p3b, W, uvSideX(p3b) });
        vertices.push_back({ p0b, W, uvSideX(p0b) });

        clothMesh.count = (GLsizei)vertices.size();
        clothMesh.primitive = GL_TRIANGLES;

        glGenVertexArrays(1, &clothMesh.vao);
        glGenBuffers(1, &clothMesh.vbo);

        glBindVertexArray(clothMesh.vao);
        glBindBuffer(GL_ARRAY_BUFFER, clothMesh.vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(TexVertex), vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, p));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, c));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, uv));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexMesh(texSh, clothMesh, M, texCloth);
        glDisable(GL_BLEND);
    }
};

// Rueda de hamster animada
struct HamsterWheel {
    float R_outer = 0.45f;
    float ringWidth = 0.20f;
    float ringThick = 0.08f;
    float R_inner = 0.37f;
    int ringSeg = 96;
    int slatCount = 16;
    float slatThick = 0.016f;
    float slatDepth = 0.070f;
    float baseW = 0.46f, baseD = 0.34f, baseH = 0.035f;
    float rodR = 0.035f, rodH = 0.78f;
    float gapToRod = 0.08f;
    float axleR = 0.028f;
    float hubR = 0.07f;
    float hubLen = 0.12f;
    glm::vec3 pos = glm::vec3(8.0f, 0.06f, -2.65f);

    GLuint texMetalRueda = 0;
    TexMesh ringOuterSide, ringInnerSide, ringFaceFront, ringFaceBack;
    TexMesh slatBox;
    TexMesh basePlate, rodCyl, axleCyl, hubCyl;

    void build() {
        texMetalRueda = loadTexture2D("Models/texturas_modelos_creados/metal_celeste.png");
        R_inner = std::max(0.05f, R_outer - ringThick);

        float y0 = -ringWidth * 0.5f, y1 = +ringWidth * 0.5f;
        ringOuterSide = makeCylinderSideUV_Planar(R_outer, y0, y1, ringSeg, 6.0f, 1.0f, 'X', 0.0f);
        ringInnerSide = makeCylinderSideUV_Planar(R_inner, y0, y1, ringSeg, 6.0f, 1.0f, 'X', 0.0f);
        ringFaceFront = makeRingFaceUV(R_inner, R_outer, y1, ringSeg, 1.0f, 1.0f, 0.0f);
        ringFaceBack = makeRingFaceUV(R_inner, R_outer, y0, ringSeg, 1.0f, 1.0f, 0.0f);

        slatBox = makeBoxUV(ringWidth * 0.98f, slatThick, slatDepth);
        basePlate = makeBoxUV(baseW, baseH, baseD);
        rodCyl = makeCylinderSideUV_Planar(rodR, 0.0f, rodH, 48, 1.0f, 6.0f, 'X', 0.0f);
        hubCyl = makeCylinderSideUV_Planar(hubR, -hubLen * 0.5f, +hubLen * 0.5f, 48, 1.0f, 1.0f, 'X', 0.0f);

        float rodX = -(R_outer + gapToRod);
        float axleLen = std::max(0.1f, std::abs(rodX) - axleR * 1.5f);
        axleCyl = makeCylinderSideUV_Planar(axleR, -axleLen * 0.5f, +axleLen * 0.5f, 36, 1.0f, 2.0f, 'X', 0.0f);
    }

    void draw(Shader& sh, const glm::mat4& V, const glm::mat4& P, const glm::mat4& Tscene, float spinAngle) {
        sh.Use();
        glUniformMatrix4fv(glGetUniformLocation(sh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(sh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M0 = glm::translate(Tscene, pos);

        // Base
        glm::mat4 Mbase = glm::translate(M0, glm::vec3(0.0f, baseH * 0.5f, 0.0f));
        drawTexMesh(sh, basePlate, Mbase, texMetalRueda);

        float centerY = baseH + 0.48f;
        float rodX = -(R_outer + gapToRod);

        // Poste
        glm::mat4 Mrod = glm::translate(M0, glm::vec3(rodX, baseH, 0.0f));
        drawTexMesh(sh, rodCyl, Mrod, texMetalRueda);

        // Centro giratorio
        glm::mat4 Mc = glm::translate(M0, glm::vec3(0.0f, centerY, 0.0f));
        glm::mat4 Mspin = glm::rotate(Mc, spinAngle, glm::vec3(1, 0, 0));

        // Aro
        glm::mat4 Mring = glm::rotate(Mspin, glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawTexMesh(sh, ringOuterSide, Mring, texMetalRueda);
        drawTexMesh(sh, ringInnerSide, Mring, texMetalRueda);
        drawTexMesh(sh, ringFaceFront, Mring, texMetalRueda);
        drawTexMesh(sh, ringFaceBack, Mring, texMetalRueda);

        // Tablillas
        for (int i = 0; i < slatCount; ++i) {
            float a = (float)i * glm::two_pi<float>() / (float)slatCount;
            glm::mat4 Ms = Mspin;
            Ms = glm::rotate(Ms, a, glm::vec3(1, 0, 0));
            Ms = glm::translate(Ms, glm::vec3(0.0f, R_inner - slatThick * 0.5f, 0.0f));
            drawTexMesh(sh, slatBox, Ms, texMetalRueda);
        }

        // Hub
        glm::mat4 Mhub = glm::rotate(Mspin, glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawTexMesh(sh, hubCyl, Mhub, texMetalRueda);

        // Eje
        glm::mat4 Maxle = glm::translate(Mc, glm::vec3(rodX * 0.5f, 0.0f, 0.0f));
        Maxle = glm::rotate(Maxle, glm::half_pi<float>(), glm::vec3(0, 0, 1));
        drawTexMesh(sh, axleCyl, Maxle, texMetalRueda);
    }
};

// Funciones auxiliares para crear arcos (túnel)
static void archBuildContours(float rOut, float thickness, float hRect, int segArc,
    std::vector<glm::vec2>& outer, std::vector<glm::vec2>& inner) {

    float rIn = std::max(0.01f, rOut - thickness);
    int segRect = std::max(1, segArc / 6);

    for (int i = 0; i <= segRect; ++i) {
        float t = (float)i / segRect;
        outer.push_back({ -rOut, t * hRect });
        inner.push_back({ -rIn, t * hRect });
    }

    for (int i = 0; i <= segArc; ++i) {
        float a = glm::pi<float>() - (float)i * glm::pi<float>() / (float)segArc;
        outer.push_back({ rOut * std::cos(a), hRect + rOut * std::sin(a) });
        inner.push_back({ rIn * std::cos(a), hRect + rIn * std::sin(a) });
    }

    for (int i = 0; i <= segRect; ++i) {
        float t = (float)i / segRect;
        outer.push_back({ +rOut, (1.0f - t) * hRect });
        inner.push_back({ +rIn, (1.0f - t) * hRect });
    }
}

static TexMesh archMakeExtruded(const std::vector<glm::vec2>& outer,
    const std::vector<glm::vec2>& inner,
    float depth) {

    const size_t N = outer.size();
    float z0 = -depth * 0.5f, z1 = depth * 0.5f;

    std::vector<float> acc(N, 0.0f);
    float total = 0.0f;
    for (size_t i = 1; i < N; ++i) {
        total += glm::length(outer[i] - outer[i - 1]);
        acc[i] = total;
    }
    if (total <= 1e-6f) total = 1.0f;

    std::vector<TexVertex> V;
    glm::vec3 W(1, 1, 1);

    auto addTri = [&](glm::vec3 A, glm::vec3 B, glm::vec3 C, glm::vec2 uA, glm::vec2 uB, glm::vec2 uC) {
        V.push_back({ A, W, uA });
        V.push_back({ B, W, uB });
        V.push_back({ C, W, uC });
        };

    float minX = +1e9f, maxX = -1e9f, minY = +1e9f, maxY = -1e9f;
    for (auto& p : outer) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }

    auto uvPlanar = [&](const glm::vec2& p) -> glm::vec2 {
        return { (p.x - minX) / (maxX - minX), (p.y - minY) / (maxY - minY) };
        };

    for (size_t i = 0; i + 1 < N; ++i) {
        glm::vec3 o0(outer[i].x, outer[i].y, z0), o1(outer[i + 1].x, outer[i + 1].y, z0);
        glm::vec3 i0(inner[i].x, inner[i].y, z0), i1(inner[i + 1].x, inner[i + 1].y, z0);

        addTri(o0, o1, i1, uvPlanar(outer[i]), uvPlanar(outer[i + 1]), uvPlanar(inner[i + 1]));
        addTri(o0, i1, i0, uvPlanar(outer[i]), uvPlanar(inner[i + 1]), uvPlanar(inner[i]));

        glm::vec3 o0b(outer[i].x, outer[i].y, z1), o1b(outer[i + 1].x, outer[i + 1].y, z1);
        glm::vec3 i0b(inner[i].x, inner[i].y, z1), i1b(inner[i + 1].x, inner[i + 1].y, z1);

        addTri(o1b, o0b, i1b, uvPlanar(outer[i + 1]), uvPlanar(outer[i]), uvPlanar(inner[i + 1]));
        addTri(i1b, o0b, i0b, uvPlanar(inner[i + 1]), uvPlanar(outer[i]), uvPlanar(inner[i]));
    }

    for (size_t i = 0; i + 1 < N; ++i) {
        float u0 = acc[i] / total, u1 = acc[i + 1] / total;

        glm::vec3 a0(outer[i].x, outer[i].y, z0), a1(outer[i + 1].x, outer[i + 1].y, z0);
        glm::vec3 b0(outer[i].x, outer[i].y, z1), b1(outer[i + 1].x, outer[i + 1].y, z1);

        V.push_back({ a0, W, {u0, 0} });
        V.push_back({ a1, W, {u1, 0} });
        V.push_back({ b1, W, {u1, 1} });
        V.push_back({ a0, W, {u0, 0} });
        V.push_back({ b1, W, {u1, 1} });
        V.push_back({ b0, W, {u0, 1} });

        glm::vec3 ia0(inner[i].x, inner[i].y, z0), ia1(inner[i + 1].x, inner[i + 1].y, z0);
        glm::vec3 ib0(inner[i].x, inner[i].y, z1), ib1(inner[i + 1].x, inner[i + 1].y, z1);

        V.push_back({ ia1, W, {u1, 0} });
        V.push_back({ ia0, W, {u0, 0} });
        V.push_back({ ib1, W, {u1, 1} });
        V.push_back({ ib1, W, {u1, 1} });
        V.push_back({ ia0, W, {u0, 0} });
        V.push_back({ ib0, W, {u0, 1} });
    }

    return makeTexMesh(V, GL_TRIANGLES);
}

static TexMesh archMakePlate(const std::vector<glm::vec2>& outer, const std::vector<glm::vec2>& inner, float z) {
    std::vector<TexVertex> V;
    glm::vec3 W(1, 1, 1);

    auto addTri = [&](glm::vec3 A, glm::vec3 B, glm::vec3 C, glm::vec2 uA, glm::vec2 uB, glm::vec2 uC) {
        V.push_back({ A, W, uA });
        V.push_back({ B, W, uB });
        V.push_back({ C, W, uC });
        };

    float minX = +1e9f, maxX = -1e9f, minY = +1e9f, maxY = -1e9f;
    for (auto& p : outer) {
        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
    }

    auto uvPlanar = [&](const glm::vec2& p) -> glm::vec2 {
        return { (p.x - minX) / (maxX - minX), (p.y - minY) / (maxY - minY) };
        };

    for (size_t i = 0; i + 1 < outer.size(); ++i) {
        glm::vec3 o0(outer[i].x, outer[i].y, z), o1(outer[i + 1].x, outer[i + 1].y, z);
        glm::vec3 i0(inner[i].x, inner[i].y, z), i1(inner[i + 1].x, inner[i + 1].y, z);

        V.push_back({ o0, W, uvPlanar(outer[i]) });
        V.push_back({ o1, W, uvPlanar(outer[i + 1]) });
        V.push_back({ i1, W, uvPlanar(inner[i + 1]) });
        V.push_back({ o0, W, uvPlanar(outer[i]) });
        V.push_back({ i1, W, uvPlanar(inner[i + 1]) });
        V.push_back({ i0, W, uvPlanar(inner[i]) });
    }

    return makeTexMesh(V, GL_TRIANGLES);
}

static TexMesh archMakeTubeUV(const std::vector<glm::vec2>& profile, float z0, float z1, float tilesU = 6.0f, float tilesV = 1.0f) {
    const size_t N = profile.size();
    std::vector<float> acc(N, 0.0f);
    float total = 0.0f;

    for (size_t i = 1; i < N; ++i) {
        total += glm::length(profile[i] - profile[i - 1]);
        acc[i] = total;
    }
    if (total <= 1e-6f) total = 1.0f;

    std::vector<TexVertex> V;
    V.reserve((N - 1) * 6);
    glm::vec3 W(1, 1, 1);

    for (size_t i = 0; i + 1 < N; ++i) {
        float u0 = (acc[i] / total) * tilesU, u1 = (acc[i + 1] / total) * tilesU;
        glm::vec2 a = profile[i], b = profile[i + 1];

        glm::vec3 p00(a.x, a.y, z0), p10(b.x, b.y, z0);
        glm::vec3 p11(b.x, b.y, z1), p01(a.x, a.y, z1);

        V.push_back({ p00, W, {u0, 0} });
        V.push_back({ p10, W, {u1, 0} });
        V.push_back({ p11, W, {u1, tilesV} });
        V.push_back({ p00, W, {u0, 0} });
        V.push_back({ p11, W, {u1, tilesV} });
        V.push_back({ p01, W, {u0, tilesV} });
    }

    return makeTexMesh(V, GL_TRIANGLES);
}

// Túnel con puertas dobles
struct TunnelDoors {
    TexMesh sandDisk;
    TexMesh frameSolid, plateExt, plateInt;
    TexMesh doorExt, doorInt;
    TexMesh glassTube;

    GLuint texArena = 0, texMetal = 0, texDoor = 0, texGlass = 0;

    float rOuter = 1.20f;
    float thickness = 0.24f;
    float hRect = 0.80f;
    float depthFrame = 0.54f;
    int segArc = 72;
    float gapZ = 2.40f;
    float plateInset = 0.010f;
    float doorInsetFromEdge = 0.004f;
    float glassInset = 0.003f;
    float sinkY = 0.008f;
    float scale = 0.70f;
    float hingeX = 0.0f;
    glm::vec3 pos = glm::vec3(0.0f, 0.0f, 6.0f);

    std::vector<glm::vec2> outer, inner, innerDoor, innerGlass;

    void build() {
        texArena = loadTexture2DWithWrap("Models/texturas_modelos_creados/arena.png", GL_REPEAT, GL_REPEAT, true);
        texMetal = loadTexture2DWithWrap("Models/texturas_modelos_creados/metal_azul.png", GL_REPEAT, GL_REPEAT, true);
        texDoor = loadTexture2DWithWrap("Models/texturas_modelos_creados/puerta.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, true);
        if (!texDoor) {
            std::cerr << "No se encontró puerta.png; usando metal.\n";
            texDoor = texMetal;
        }
        texGlass = loadTexture2DWithWrap("Models/texturas_modelos_creados/cristal_1.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, true);

        sandDisk = makeDiskUV(6.0f, 0.0f, 192, 6.0f, 6.0f, 0.0f);
        archBuildContours(rOuter, thickness, hRect, segArc, outer, inner);

        frameSolid = archMakeExtruded(outer, inner, depthFrame);
        plateExt = archMakePlate(outer, inner, +depthFrame * 0.5f - plateInset);
        plateInt = archMakePlate(outer, inner, -depthFrame * 0.5f + plateInset);

        innerDoor = inner;
        auto shrink = [&](std::vector<glm::vec2>& poly, float dx) {
            for (auto& p : poly) {
                glm::vec2 center(0.0f, hRect);
                glm::vec2 v = p - center;
                float L = glm::length(v);
                if (p.y >= hRect) {
                    if (L > 1e-6f) v *= (std::max(0.0f, L - dx) / L);
                    p = center + v;
                }
                else {
                    p.x = (p.x > 0.0f) ? (p.x - dx) : (p.x + dx);
                }
            }
            };
        shrink(innerDoor, doorInsetFromEdge);

        hingeX = innerDoor.front().x;
        for (const auto& p : innerDoor) hingeX = std::min(hingeX, p.x);

        float zExt = +depthFrame * 0.5f - plateInset - 0.006f;
        float zInt = -depthFrame * 0.5f + plateInset + 0.006f;

        doorExt = archMakePlate(innerDoor, std::vector<glm::vec2>(innerDoor.size(), glm::vec2(0, 0)), zExt);
        doorInt = archMakePlate(innerDoor, std::vector<glm::vec2>(innerDoor.size(), glm::vec2(0, 0)), zInt);

        innerGlass = inner;
        shrink(innerGlass, glassInset);
        float len = std::max(0.30f, gapZ - 0.02f);
        glassTube = archMakeTubeUV(innerGlass, -len * 0.5f, +len * 0.5f, 6.0f, 1.0f);
    }

    void drawFrame(Shader& sh, const glm::mat4& M) {
        drawTexMesh(sh, frameSolid, M, texMetal);
        drawTexMesh(sh, plateExt, M, texMetal);
        drawTexMesh(sh, plateInt, M, texMetal);
    }

    void drawDoorAnimated(Shader& sh, const TexMesh& doorMesh, const glm::mat4& Mframe, float angle) {
        glm::mat4 M = glm::translate(Mframe, glm::vec3(hingeX, 0.0f, 0.0f));
        M = glm::rotate(M, angle, glm::vec3(0, 1, 0));
        M = glm::translate(M, glm::vec3(-hingeX, 0.0f, 0.0f));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexMesh(sh, doorMesh, M, texDoor);
        glDisable(GL_BLEND);
    }

    void drawGlass(Shader& sh, const glm::mat4& T) {
        glm::mat4 M = T;

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        bool cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);

        drawTexMesh(sh, glassTube, M, texGlass);

        if (cullWas) glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 T = glm::translate(glm::mat4(1.0f), pos);
        T = glm::scale(T, glm::vec3(scale));

        glm::mat4 Mext = glm::translate(T, glm::vec3(0.0f, 0.0f, +gapZ * 0.5f));
        glm::mat4 Mint = glm::translate(T, glm::vec3(0.0f, 0.0f, -gapZ * 0.5f));

        drawFrame(texSh, Mext);
        drawFrame(texSh, Mint);
        drawGlass(texSh, T);
        drawDoorAnimated(texSh, doorExt, Mext, gDoorExtAng);
        drawDoorAnimated(texSh, doorInt, Mint, gDoorIntAng);
    }
};

// Cartel de Texas con animación de viento
struct TexasSign {
    TexMesh signQuad;
    GLuint texTexas = 0;

    float width = 1.177f;
    float height = 0.941f;
    float thickness = 0.02f;
    glm::vec3 pos = glm::vec3(8.0f, 0.75f, 2.3f);
    float yaw = 180.0f;
    TexMesh signBox;

    void build() {
        texTexas = loadTexture2DWithWrap("Models/texturas_modelos_creados/bandera_texas.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);

        if (!texTexas) {
            std::cerr << "No se pudo cargar la textura bandera_texas.png\n";
            texTexas = makeSolidTexRGBA(255, 200, 200, 255);
        }

        float w = width * 0.1f;
        float h = height * 0.1f;

        auto frontQuad = quad(
            { -w, -h, 0.0f },
            { w, -h, 0.0f },
            { w, h, 0.0f },
            { -w, h, 0.0f }
        );

        auto backQuad = quad(
            { w, -h, -thickness },
            { -w, -h, -thickness },
            { -w, h, -thickness },
            { w, h, -thickness }
        );

        std::vector<TexVertex> vertices;
        vertices.insert(vertices.end(), frontQuad.begin(), frontQuad.end());
        vertices.insert(vertices.end(), backQuad.begin(), backQuad.end());

        signQuad.count = (GLsizei)vertices.size();
        signQuad.primitive = GL_TRIANGLES;

        glGenVertexArrays(1, &signQuad.vao);
        glGenBuffers(1, &signQuad.vbo);

        glBindVertexArray(signQuad.vao);
        glBindBuffer(GL_ARRAY_BUFFER, signQuad.vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(TexVertex), vertices.data(), GL_STATIC_DRAW);

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, p));
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, c));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(TexVertex), (void*)offsetof(TexVertex, uv));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
        signBox = makeBoxUV(width + 0.05f, height + 0.05f, thickness + 0.02f);
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P) {
        if (!gShowTexasSign) return;

        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glm::mat4 M = glm::translate(glm::mat4(1.0f), pos);
        M = glm::rotate(M, glm::radians(yaw), glm::vec3(0, 1, 0));
        M = glm::rotate(M, glm::radians(5.0f), glm::vec3(1, 0, 0));

        if (gWindEffectActive) {
            float windOscillation = std::sin(gWindEffectTime * 8.0f) * 0.15f * std::exp(-gWindEffectTime * 2.0f);
            M = glm::rotate(M, windOscillation, glm::vec3(0, 0, 1));
            float swing = std::sin(gWindEffectTime * 6.0f) * 0.02f * std::exp(-gWindEffectTime * 1.5f);
            M = glm::translate(M, glm::vec3(swing, 0.0f, 0.0f));
        }

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexMesh(texSh, signQuad, M, texTexas);
        glDisable(GL_BLEND);
    }
};

// Robot Karen con animaciones
struct Karen {
    TexMesh headFB, headLR, headUD;
    TexMesh screenQuad, neckSide, neckCapTop, neckCapBot, baseBox;
    MeshSimple wheelDisk;
    TexMesh wheelInnerUV;
    MeshSimple panelQuad;

    GLuint texHeadFB = 0, texHeadLR = 0, texHeadUD = 0;
    GLuint texBodyRepeat = 0, texScreenClamp = 0;

    float headW = 0.65f, headH = 0.45f, headD = 0.12f;
    float neckH = 0.80f, neckR = 0.02f;
    float baseW = 0.50f, baseH = 0.20f, baseD = 0.40f;
    float wheelR = 0.09f;

    float FB_uScale = 1.20f, FB_vScale = 1.00f, FB_rotDeg = 0.0f;
    float LR_uScale = 1.12f, LR_vScale = 1.00f, LR_rotDeg = 0.0f;
    float UD_uScale = 1.00f, UD_vScale = 1.00f, UD_rotDeg = 0.0f;
    float scale = 0.60f;

    void build() {
        texHeadFB = loadTexture2DWithWrap("Models/texturas_modelos_creados/karen_cabeza_aya.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
        texHeadLR = loadTexture2DWithWrap("Models/texturas_modelos_creados/karen_cabeza_laterales.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
        texHeadUD = loadTexture2DWithWrap("Models/texturas_modelos_creados/karen_cabeza_sup_inf.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
        texBodyRepeat = loadTexture2DWithWrap("Models/texturas_modelos_creados/karen_metal2.png", GL_REPEAT, GL_REPEAT);
        texScreenClamp = loadTexture2DWithWrap("Models/texturas_modelos_creados/karen_pantalla.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);

        float tile = 0.15f;
        auto reps = [&](float span) { return repsSnap(span, tile); };

        baseBox = makeBoxUVTiled(
            baseW, baseH, baseD,
            { reps(baseW), reps(baseH) },
            { reps(baseD), reps(baseH) },
            { reps(baseW), reps(baseD) }
        );

        float tilesU = glm::max(1.0f, std::floor(repsSnap(2.0f * neckR, tile) * 0.5f));
        float tilesV = glm::max(1.0f, std::floor(repsSnap(neckH, tile) * 0.5f));
        float y0 = -0.01f, y1 = neckH + 0.01f;

        neckSide = makeCylinderSideUV_Planar(neckR, y0, y1, 128, tilesU, tilesV, 'X', glm::pi<float>());
        neckCapTop = makeDiskUV(neckR, y1, 64);
        neckCapBot = makeDiskUV(neckR, y0, 64);

        float x = headW * 0.5f, y = headH * 0.5f, z = headD * 0.5f;

        auto qFront = quad({ -x,-y, z }, { x,-y, z }, { x, y, z }, { -x, y, z });
        auto qBack = quad({ x,-y,-z }, { -x,-y,-z }, { -x, y,-z }, { x, y,-z });
        transformQuadUV(qFront, FB_rotDeg, FB_uScale, FB_vScale);
        transformQuadUV(qBack, FB_rotDeg, FB_uScale, FB_vScale);
        headFB = makeTwoQuads(qFront, qBack);

        auto qRight = quad({ x,-y, z }, { x,-y,-z }, { x, y,-z }, { x, y, z });
        auto qLeft = quad({ -x,-y,-z }, { -x,-y, z }, { -x, y, z }, { -x, y,-z });
        transformQuadUV(qRight, LR_rotDeg, LR_uScale, LR_vScale);
        transformQuadUV(qLeft, LR_rotDeg, LR_uScale, LR_vScale);
        headLR = makeTwoQuads(qRight, qLeft);

        auto qTop = quad({ -x, y, z }, { x, y, z }, { x, y,-z }, { -x, y,-z });
        auto qBottom = quad({ -x,-y,-z }, { x,-y,-z }, { x,-y, z }, { -x,-y, z });
        transformQuadUV(qTop, UD_rotDeg, UD_uScale, UD_vScale);
        transformQuadUV(qBottom, UD_rotDeg, UD_uScale, UD_vScale);
        headUD = makeTwoQuads(qTop, qBottom);

        screenQuad = makeBoxUVTiled(headW * 0.98f, headH * 0.98f, 0.001f, { 1,1 }, { 1,1 }, { 1,1 });

        wheelR = 0.09f;
        wheelDisk = makeDisk(wheelR, 0.0f, 48);
        wheelInnerUV = makeDiskUV(wheelR * 0.45f, 0.0f, 48);
        panelQuad = makeMeshPos({
            {-0.14f, -0.05f, 0.0f}, { 0.14f,-0.05f,0.0f}, { 0.14f, 0.05f,0.0f},
            {-0.14f,-0.05f, 0.0f}, { 0.14f, 0.05f,0.0f}, {-0.14f, 0.05f,0.0f}
            });
    }

    void draw(Shader& texSh, Shader& colorSh, const glm::mat4& T, const glm::mat4& V, const glm::mat4& P, float headYawDeg = 0.0f) {
        glm::mat4 TKaren = glm::scale(T, glm::vec3(scale));

        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        // Base
        drawTexMesh(texSh, baseBox, glm::translate(TKaren, glm::vec3(0.0f, baseH * 0.5f, 0.0f)), texBodyRepeat);

        const float zOff = baseD * 0.28f;
        const float xOff = baseW * 0.55f;
        const float yWheel = wheelR * 0.62f;
        const float eps = 0.001f;

        // Ruedas izquierdas
        for (float z : { -zOff, zOff }) {
            glm::mat4 Mw = glm::translate(TKaren, glm::vec3(-xOff, yWheel, z));
            Mw = glm::rotate(Mw, -glm::half_pi<float>(), glm::vec3(0, 0, 1));
            drawColored(colorSh, wheelDisk, Mw, glm::vec3(0.05f));
            glm::mat4 MwR = glm::translate(Mw, glm::vec3(-eps, 0.0f, 0.0f));
            drawTexMesh(texSh, wheelInnerUV, MwR, texBodyRepeat);
        }

        // Ruedas derechas
        for (float z : { -zOff, zOff }) {
            glm::mat4 Mw = glm::translate(TKaren, glm::vec3(xOff, yWheel, z));
            Mw = glm::rotate(Mw, glm::half_pi<float>(), glm::vec3(0, 0, 1));
            drawColored(colorSh, wheelDisk, Mw, glm::vec3(0.05f));
            glm::mat4 MwR = glm::translate(Mw, glm::vec3(eps, 0.0f, 0.0f));
            drawTexMesh(texSh, wheelInnerUV, MwR, texBodyRepeat);
        }

        // Cuello
        glm::mat4 Mneck = glm::translate(TKaren, glm::vec3(0.0f, baseH, 0.0f));
        drawTexMesh(texSh, neckSide, Mneck, texBodyRepeat);
        drawTexMesh(texSh, neckCapTop, Mneck, texBodyRepeat);
        drawTexMesh(texSh, neckCapBot, Mneck, texBodyRepeat);

        // Cabeza
        float headY = baseH + neckH + 0.005f;
        glm::mat4 Mhead = glm::translate(TKaren, glm::vec3(0.0f, headY + headH * 0.5f, 0.0f));
        Mhead = glm::rotate(Mhead, glm::radians(clampf(headYawDeg, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT)), glm::vec3(0, 1, 0));

        drawTexMesh(texSh, headFB, Mhead, texHeadFB);
        drawTexMesh(texSh, headLR, Mhead, texHeadLR);
        drawTexMesh(texSh, headUD, Mhead, texHeadUD);

        // Pantalla
        glm::mat4 Mscr = glm::translate(Mhead, glm::vec3(0.0f, 0.0f, headD * 0.51f));
        drawTexMesh(texSh, screenQuad, Mscr, texScreenClamp);

        // Panel rojo
        glm::mat4 Mpanel = glm::translate(TKaren, glm::vec3(0.0f, baseH * 0.55f, baseD * 0.505f));
        drawColored(colorSh, panelQuad, Mpanel, glm::vec3(0.90f, 0.20f, 0.20f));
    }
};

// Sistema de partículas para burbujas
struct Bubble {
    glm::vec3 base;
    float y;
    float r;
    float ampX, ampZ;
    float freq;
    float phase;
    float speedY;
    float t0;
};

struct BubbleSystem {
    TexMesh sphere;
    GLuint tex = 0;
    std::vector<Bubble> list;
    int maxBubbles = 300;

    void buildMesh() {
        sphere = makeSphereUV(1.0f, 28, 40);
    }

    void setTexture(GLuint t) {
        tex = t;
    }

    void spawnBurst(const glm::vec3& origin, float tNow, int n = 8) {
        if ((int)list.size() >= maxBubbles) return;

        for (int i = 0; i < n; ++i) {
            Bubble b;
            float rx = ((std::rand() % 1000) / 1000.0f - 0.5f) * 0.20f;
            float rz = ((std::rand() % 1000) / 1000.0f - 0.5f) * 0.20f;
            b.base = origin + glm::vec3(rx, 0.0f, rz);
            b.y = origin.y;
            b.r = 0.04f + ((std::rand() % 1000) / 1000.0f) * 0.035f;
            b.ampX = 0.08f + ((std::rand() % 1000) / 1000.0f) * 0.06f;
            b.ampZ = 0.08f + ((std::rand() % 1000) / 1000.0f) * 0.06f;
            b.freq = 1.8f + ((std::rand() % 1000) / 1000.0f) * 1.2f;
            b.phase = ((std::rand() % 1000) / 1000.0f) * glm::two_pi<float>();
            b.speedY = 0.35f + ((std::rand() % 1000) / 1000.0f) * 0.25f;
            b.t0 = tNow;
            list.push_back(b);
            if ((int)list.size() >= maxBubbles) break;
        }
    }

    void update(float tNow, float dt) {
        for (auto& b : list) {
            b.y += b.speedY * dt;
        }

        list.erase(std::remove_if(list.begin(), list.end(), [&](const Bubble& b) {
            bool tooHigh = (b.y > 3.2f);
            bool tooOld = (tNow - b.t0 > 10.0f);
            return tooHigh || tooOld;
            }), list.end());
    }

    void draw(Shader& texSh, const glm::mat4& V, const glm::mat4& P, float tNow) {
        texSh.Use();
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "view"), 1, GL_FALSE, glm::value_ptr(V));
        glUniformMatrix4fv(glGetUniformLocation(texSh.Program, "projection"), 1, GL_FALSE, glm::value_ptr(P));

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        GLboolean cullWas = glIsEnabled(GL_CULL_FACE);
        glDisable(GL_CULL_FACE);

        for (const auto& b : list) {
            float x = b.base.x + b.ampX * std::sin(b.freq * (tNow - b.t0) + b.phase);
            float z = b.base.z + b.ampZ * std::cos(b.freq * (tNow - b.t0) + b.phase);

            glm::mat4 M(1.0f);
            M = glm::translate(M, glm::vec3(x, b.y, z));
            M = glm::scale(M, glm::vec3(b.r));
            drawTexMesh(texSh, sphere, M, tex);
        }

        if (cullWas) glEnable(GL_CULL_FACE);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
    }
};

// Variables globales para burbujas
BubbleSystem gBubbles;
GLuint gTexTornasol = 0;
bool gSpawnB = false;

// Función principal
int main() {
    std::srand((unsigned)std::time(nullptr));

    // Inicialización de GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Casa de Patricio y Casa de Arenita - Espacio Compartido", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwGetFramebufferSize(window, &SCREEN_WIDTH, &SCREEN_HEIGHT);

    glfwSetKeyCallback(window, KeyCallback);
    glfwSetCursorPosCallback(window, MouseCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to init GLEW\n";
        return -1;
    }

    glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    glEnable(GL_DEPTH_TEST);

    // Shaders
    Shader colorShader("Shader/core.vs", "Shader/core.frag");
    Shader texShader("Shader/lamp.vs", "Shader/lamp.frag");

    // Construcción de escenas y objetos
    EscenaBase escena;
    escena.build();

    CasaPatricio casaPatricio;
    casaPatricio.build();
    Sofa sofa;
    sofa.build();
    Television tv;
    tv.build();
    Lampara lamp;
    lamp.build();

    ObjModel boat;
    boat.load("Models/Modelos externos/coche/spongebob_boatmobile__sketchfabweeklychallenge.obj");

    // Configuración de posiciones
    sofa.pos = glm::vec3(-8.0f, 0.0f, -0.5f);
    sofa.yawDeg = 0.0f;
    sofa.scale = 0.8f;

    tv.pos = glm::vec3(-8.0f, 0.25f, 0.35f);
    tv.yawDeg = 180.0f;

    lamp.pos = glm::vec3(-8.0f, 0.445f, 0.35f);

    CasaArenita casaArenita;
    casaArenita.build();
    FurnitureSet furn;
    furn.build();
    TableCloth tableCloth;
    tableCloth.build();
    HamsterWheel wheel;
    wheel.build();
    TunnelDoors tunnel;
    tunnel.build();

    float domeEdgeZ = casaArenita.R_anillo * casaArenita.interiorScale;
    float extraClearanceZ = 0.20f;
    tunnel.pos = glm::vec3(8.0f, 0.0f, domeEdgeZ + (tunnel.gapZ * tunnel.scale * 0.5f) + extraClearanceZ);

    TexasSign texasSign;
    texasSign.build();
    Karen karen;
    karen.build();

    gBubbles.buildMesh();
    gTexTornasol = loadTexture2DWithWrap("Models/texturas_modelos_creados/tornasol_transp.png", GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE);
    gBubbles.setTexture(gTexTornasol);

    glm::mat4 TScene = glm::mat4(1.0f);

    // Loop principal
    while (!glfwWindowShouldClose(window)) {
        float t = (float)glfwGetTime();
        deltaTime = t - lastFrame;
        lastFrame = t;

        glfwPollEvents();
        DoMovement();

        // Procesamiento de controles
        if (g_toggleQ) {
            casaPatricio.toggleOpen();
            g_toggleQ = false;
        }
        if (g_toggleLamp) {
            lamp.toggle();
            g_toggleLamp = false;
        }
        if (g_toggleMoon) {
            escena.night = !escena.night;
            g_toggleMoon = false;
        }
        if (g_toggleBoat) {
            g_boatMoving = !g_boatMoving;
            g_toggleBoat = false;
        }

        // Actualizaciones de animación
        casaPatricio.update(deltaTime);
        lamp.update(deltaTime);

        if (g_boatMoving) {
            g_boatAngle += g_boatSpeed * deltaTime;
            if (g_boatAngle > glm::two_pi<float>())
                g_boatAngle -= glm::two_pi<float>();
        }

        if (gSpinWheel) {
            gWheelAngle += gWheelSpeed * deltaTime;
            if (gWheelAngle > glm::two_pi<float>())
                gWheelAngle = std::fmod(gWheelAngle, glm::two_pi<float>());
        }

        auto advance = [&](float& ang, bool open) {
            float target = open ? kDoorOpenAngle : 0.0f;
            float diff = target - ang;
            float step = glm::clamp(diff, -kDoorSpeed * deltaTime, kDoorSpeed * deltaTime);
            ang += step;
            };

        advance(gDoorExtAng, gDoorExtOpen);
        advance(gDoorIntAng, gDoorIntOpen);

        UpdateKarenAuto(deltaTime);
        Animation();

        if (gWindEffectActive) {
            gWindEffectTime += deltaTime;
            if (gWindEffectTime >= kWindEffectDuration) {
                gWindEffectActive = false;
                gWindEffectTime = 0.0f;
            }
        }

        if (gSpawnB) {
            glm::vec3 spawnLocal = glm::vec3(-1.0f, 0.30f, 5.60f);
            glm::vec3 spawnWorld = spawnLocal;
            gBubbles.spawnBurst(spawnWorld, t, 10);
            gSpawnB = false;
        }

        gBubbles.update(t, deltaTime);

        // Limpieza de pantalla
        if (escena.night) glClearColor(0.04f, 0.07f, 0.12f, 1.0f);
        else glClearColor(0.10f, 0.14f, 0.20f, 1.0f);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Matrices de vista y proyección
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 proj = glm::perspective(glm::radians(camera.GetZoom()),
            (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, 0.1f, 100.0f);

        // Dibujado de escenas
        escena.draw(texShader, view, proj);
        casaPatricio.draw(texShader, view, proj);

        // Boatmobile
        {
            glm::vec3 center = casaPatricio.pos;
            glm::vec3 boatPos(
                center.x + g_boatRadius * std::cos(g_boatAngle),
                g_boatHeight,
                center.z + g_boatRadius * std::sin(g_boatAngle)
            );

            glm::vec3 dir(-std::sin(g_boatAngle), 0.0f, std::cos(g_boatAngle));
            float yaw = std::atan2(dir.x, dir.z);

            glm::mat4 Mboat = glm::translate(glm::mat4(1.0f), boatPos);
            Mboat = glm::rotate(Mboat, yaw, glm::vec3(0, 1, 0));
            Mboat = glm::scale(Mboat, glm::vec3(g_boatScale));

            boat.draw(texShader, Mboat);
        }

        sofa.draw(texShader, view, proj);
        tv.draw(texShader, view, proj);
        lamp.draw(texShader, view, proj);
        casaArenita.draw(texShader, colorShader, view, proj, TScene);
        furn.draw(texShader, view, proj, TScene);
        tableCloth.draw(texShader, view, proj);
        wheel.draw(texShader, view, proj, TScene, gWheelAngle);
        tunnel.draw(texShader, view, proj);
        texasSign.draw(texShader, view, proj);

        // Karen
        {
            glm::mat4 TKaren = glm::mat4(1.0f);
            TKaren = glm::translate(TKaren, glm::vec3(karenPosX, karenPosY, karenPosZ));
            TKaren = glm::rotate(TKaren, glm::radians(karenRotY), glm::vec3(0, 1, 0));
            karen.draw(texShader, colorShader, TKaren, view, proj, karenHeadYaw);
        }

        // Burbujas
        gBubbles.draw(texShader, view, proj, t);

        glfwSwapBuffers(window);
    }

    glfwTerminate();
    return 0;
}

// Movimiento de la cámara
void DoMovement() {
    if (keys[GLFW_KEY_W] || keys[GLFW_KEY_UP])    camera.ProcessKeyboard(FORWARD, deltaTime);
    if (keys[GLFW_KEY_S] || keys[GLFW_KEY_DOWN])  camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (keys[GLFW_KEY_A] || keys[GLFW_KEY_LEFT])  camera.ProcessKeyboard(LEFT, deltaTime);
    if (keys[GLFW_KEY_D] || keys[GLFW_KEY_RIGHT]) camera.ProcessKeyboard(RIGHT, deltaTime);

    // Controles manuales de Karen
    if (!gKarenAuto) {
        const float step = 0.02f;
        const float rotStep = 1.0f;

        if (keys[GLFW_KEY_I]) karenPosZ -= step;
        if (keys[GLFW_KEY_K]) karenPosZ += step;
        if (keys[GLFW_KEY_J]) karenPosX -= step;
        if (keys[GLFW_KEY_L]) karenPosX += step;
        if (keys[GLFW_KEY_U]) karenRotY += rotStep;
        if (keys[GLFW_KEY_O]) karenRotY -= rotStep;
        if (keys[GLFW_KEY_Z]) karenHeadYaw = clampf(karenHeadYaw - 0.6f, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);
        if (keys[GLFW_KEY_X]) karenHeadYaw = clampf(karenHeadYaw + 0.6f, -HEAD_YAW_LIMIT, HEAD_YAW_LIMIT);

        ClampKarenXZ();
    }
}

// Callback de teclado
void KeyCallback(GLFWwindow* w, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(w, GL_TRUE);

    // Controles Casa de Patricio
    if (key == GLFW_KEY_Q && action == GLFW_PRESS) g_toggleQ = true;
    if (key == GLFW_KEY_L && action == GLFW_PRESS) g_toggleLamp = true;
    if (key == GLFW_KEY_T && action == GLFW_PRESS) g_toggleMoon = true;
    if (key == GLFW_KEY_M && action == GLFW_PRESS) g_toggleBoat = true;

    // Controles Casa de Arenita
    if (key == GLFW_KEY_R && action == GLFW_PRESS) gSpinWheel = !gSpinWheel;
    if (key == GLFW_KEY_F && action == GLFW_PRESS) gDoorExtOpen = !gDoorExtOpen;
    if (key == GLFW_KEY_G && action == GLFW_PRESS) {
        gDoorIntOpen = !gDoorIntOpen;
        gWindEffectActive = true;
        gWindEffectTime = 0.0f;
    }
    if (key == GLFW_KEY_T && action == GLFW_PRESS) gShowTexasSign = !gShowTexasSign;

    if (key >= 0 && key < 1024)
        keys[key] = (action != GLFW_RELEASE);

    // Karen Auto
    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        if (!gKarenAuto) StartKarenAuto();
        else StopKarenAuto();
    }

    // Keyframes Karen
    if (!gKarenAuto) {
        if (key == GLFW_KEY_P && action == GLFW_PRESS) saveFrame();
        if (key == GLFW_KEY_ENTER && action == GLFW_PRESS) {
            if (!play && FrameIndex > 1) {
                resetElements();
                playIndex = 0;
                i_curr_steps = 0;
                interpolation();
                play = true;
                std::cout << "Reproduciendo animación (" << FrameIndex << " frames)\n";
            }
            else if (play) {
                play = false;
                std::cout << "Animación pausada\n";
            }
        }
    }
    else {
        if (key == GLFW_KEY_ENTER && action == GLFW_PRESS) {
            std::cout << "[KAREN AUTO] Desactiva con 'C' para usar keyframes.\n";
        }
    }

    // Burbujas
    if (key == GLFW_KEY_B && action == GLFW_PRESS) gSpawnB = true;
}

// Callback del mouse
void MouseCallback(GLFWwindow*, double xpos, double ypos) {
    if (firstMouse) {
        lastX = (GLfloat)xpos;
        lastY = (GLfloat)ypos;
        firstMouse = false;
    }

    GLfloat xoffset = (GLfloat)xpos - lastX;
    GLfloat yoffset = lastY - (GLfloat)ypos;
    lastX = (GLfloat)xpos;
    lastY = (GLfloat)ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}