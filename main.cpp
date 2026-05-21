#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "shader.h"

#include <ft2build.h>
#include FT_FREETYPE_H

#include <iostream>
#include <vector>
#include <map>
#include <string>
#include <algorithm>
#include <cmath>

// --- YAPILAR ---
struct Character {
    unsigned int TextureID;
    glm::ivec2   Size;
    glm::ivec2   Bearing;
    unsigned int Advance;
};

struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

struct Mesh3D {
    unsigned int VAO;
    unsigned int VBO;
    unsigned int vertexCount;
};

// --- DÜNYA VE KAMERA DEĞİŞKENLERİ ---
glm::vec3 cameraTarget(0.0f, 0.6f, 0.0f);
float cameraRadius = 8.0f;
float cameraYaw = -45.0f;
float cameraPitch = 20.0f;

double lastX = 600.0, lastY = 400.0;
bool firstMouse = true;
bool mousePressed = false;

// Gün/Gece döngüsü ve aydınlatma
float sunAngle = 45.0f; // Başlangıç güneş açısı (45 derece)
bool animateSun = true;
bool usePointLight = true; // Gece olunca veya manuel açılan lamba

// HUD için karakter seti ve VBO
std::map<char, Character> Characters;
unsigned int textVAO, textVBO;

// --- GEOMETRİ TANIMLARI ---

// 1. Standart 3D Küp (Pozisyon, Normal, UV)
float cubeVertices[] = {
    // Pozisyon            // Normaller          // UV
    // Arka Yüz
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,
     0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  0.0f, 0.0f,

    // Ön Yüz
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  1.0f, 1.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  0.0f, 0.0f,

    // Sol Yüz
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
    -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

    // Sağ Yüz
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  0.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,  1.0f, 0.0f,

    // Alt Yüz
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,
     0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 1.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
     0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,  0.0f, 1.0f,

    // Üst Yüz
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f,
     0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 1.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
     0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  1.0f, 0.0f,
    -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 0.0f,
    -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,  0.0f, 1.0f
};

// 2. Çatı Üçgen Prizma (Z ekseni yönünde uzanan prizma)
float prismVertices[] = {
    // Pozisyon            // Normaller          // UV
    // Ön Üçgen Cap
    -0.5f, 0.0f,  0.5f,   0.0f,  0.0f,  1.0f,   0.0f, 0.0f,
     0.5f, 0.0f,  0.5f,   0.0f,  0.0f,  1.0f,   1.0f, 0.0f,
     0.0f, 0.5f,  0.5f,   0.0f,  0.0f,  1.0f,   0.5f, 1.0f,

    // Arka Üçgen Cap
     0.5f, 0.0f, -0.5f,   0.0f,  0.0f, -1.0f,   0.0f, 0.0f,
    -0.5f, 0.0f, -0.5f,   0.0f,  0.0f, -1.0f,   1.0f, 0.0f,
     0.0f, 0.5f, -0.5f,   0.0f,  0.0f, -1.0f,   0.5f, 1.0f,

    // Sol Eğik Yüz (2 üçgen)
    -0.5f,  0.0f, -0.5f, -0.7071f, 0.7071f, 0.0f,  0.0f, 0.0f,
    -0.5f,  0.0f,  0.5f, -0.7071f, 0.7071f, 0.0f,  1.0f, 0.0f,
     0.0f,  0.5f,  0.5f, -0.7071f, 0.7071f, 0.0f,  1.0f, 1.0f,
     0.0f,  0.5f,  0.5f, -0.7071f, 0.7071f, 0.0f,  1.0f, 1.0f,
     0.0f,  0.5f, -0.5f, -0.7071f, 0.7071f, 0.0f,  0.0f, 1.0f,
    -0.5f,  0.0f, -0.5f, -0.7071f, 0.7071f, 0.0f,  0.0f, 0.0f,

    // Sağ Eğik Yüz (2 üçgen)
     0.0f,  0.5f, -0.5f,  0.7071f, 0.7071f, 0.0f,  0.0f, 1.0f,
     0.0f,  0.5f,  0.5f,  0.7071f, 0.7071f, 0.0f,  1.0f, 1.0f,
     0.5f,  0.0f,  0.5f,  0.7071f, 0.7071f, 0.0f,  1.0f, 0.0f,
     0.5f,  0.0f,  0.5f,  0.7071f, 0.7071f, 0.0f,  1.0f, 0.0f,
     0.5f,  0.0f, -0.5f,  0.7071f, 0.7071f, 0.0f,  0.0f, 0.0f,
     0.0f,  0.5f, -0.5f,  0.7071f, 0.7071f, 0.0f,  0.0f, 1.0f,

    // Alt Yüz (2 üçgen)
    -0.5f,  0.0f, -0.5f,  0.0f, -1.0f,  0.0f,   0.0f, 1.0f,
     0.5f,  0.0f, -0.5f,  0.0f, -1.0f,  0.0f,   1.0f, 1.0f,
     0.5f,  0.0f,  0.5f,  0.0f, -1.0f,  0.0f,   1.0f, 0.0f,
     0.5f,  0.0f,  0.5f,  0.0f, -1.0f,  0.0f,   1.0f, 0.0f,
    -0.5f,  0.0f,  0.5f,  0.0f, -1.0f,  0.0f,   0.0f, 0.0f,
    -0.5f,  0.0f, -0.5f,  0.0f, -1.0f,  0.0f,   0.0f, 1.0f
};

// --- DİNAMİK GEOMETRİ ÜRETEÇLERİ ---

// Silindir Üreteci (Ağaç Gövdeleri İçin)
std::vector<Vertex> generateCylinder(float radius, float height, int slices) {
    std::vector<Vertex> vertices;
    for (int i = 0; i < slices; ++i) {
        float theta1 = ((float)i / slices) * 2.0f * 3.1415926f;
        float theta2 = ((float)(i + 1) / slices) * 2.0f * 3.1415926f;
        
        float cos1 = cos(theta1), sin1 = sin(theta1);
        float cos2 = cos(theta2), sin2 = sin(theta2);
        
        glm::vec3 n1 = glm::normalize(glm::vec3(cos1, 0.0f, sin1));
        glm::vec3 n2 = glm::normalize(glm::vec3(cos2, 0.0f, sin2));
        
        glm::vec3 p1_bot(radius * cos1, 0.0f, radius * sin1);
        glm::vec3 p2_bot(radius * cos2, 0.0f, radius * sin2);
        glm::vec3 p1_top(radius * cos1, height, radius * sin1);
        glm::vec3 p2_top(radius * cos2, height, radius * sin2);
        
        float u1 = (float)i / slices;
        float u2 = (float)(i + 1) / slices;
        
        // Yan Yüzey Üçgen 1
        vertices.push_back({p1_bot, n1, glm::vec2(u1, 0.0f)});
        vertices.push_back({p2_bot, n2, glm::vec2(u2, 0.0f)});
        vertices.push_back({p2_top, n2, glm::vec2(u2, 1.0f)});
        
        // Yan Yüzey Üçgen 2
        vertices.push_back({p1_bot, n1, glm::vec2(u1, 0.0f)});
        vertices.push_back({p2_top, n2, glm::vec2(u2, 1.0f)});
        vertices.push_back({p1_top, n1, glm::vec2(u1, 1.0f)});
    }
    // Alt Kapak
    for (int i = 0; i < slices; ++i) {
        float theta1 = ((float)i / slices) * 2.0f * 3.1415926f;
        float theta2 = ((float)(i + 1) / slices) * 2.0f * 3.1415926f;
        float cos1 = cos(theta1), sin1 = sin(theta1);
        float cos2 = cos(theta2), sin2 = sin(theta2);
        glm::vec3 n(0.0f, -1.0f, 0.0f);
        vertices.push_back({glm::vec3(0.0f, 0.0f, 0.0f), n, glm::vec2(0.5f, 0.5f)});
        vertices.push_back({glm::vec3(radius * cos2, 0.0f, radius * sin2), n, glm::vec2(0.5f + 0.5f * cos2, 0.5f + 0.5f * sin2)});
        vertices.push_back({glm::vec3(radius * cos1, 0.0f, radius * sin1), n, glm::vec2(0.5f + 0.5f * cos1, 0.5f + 0.5f * sin1)});
    }
    // Üst Kapak
    for (int i = 0; i < slices; ++i) {
        float theta1 = ((float)i / slices) * 2.0f * 3.1415926f;
        float theta2 = ((float)(i + 1) / slices) * 2.0f * 3.1415926f;
        float cos1 = cos(theta1), sin1 = sin(theta1);
        float cos2 = cos(theta2), sin2 = sin(theta2);
        glm::vec3 n(0.0f, 1.0f, 0.0f);
        vertices.push_back({glm::vec3(0.0f, height, 0.0f), n, glm::vec2(0.5f, 0.5f)});
        vertices.push_back({glm::vec3(radius * cos1, height, radius * sin1), n, glm::vec2(0.5f + 0.5f * cos1, 0.5f + 0.5f * sin1)});
        vertices.push_back({glm::vec3(radius * cos2, height, radius * sin2), n, glm::vec2(0.5f + 0.5f * cos2, 0.5f + 0.5f * sin2)});
    }
    return vertices;
}

// Koni Üreteci (Çam Ağacı Yaprakları İçin)
std::vector<Vertex> generateCone(float radius, float height, int slices) {
    std::vector<Vertex> vertices;
    glm::vec3 tip(0.0f, height, 0.0f);
    for (int i = 0; i < slices; ++i) {
        float theta1 = ((float)i / slices) * 2.0f * 3.1415926f;
        float theta2 = ((float)(i + 1) / slices) * 2.0f * 3.1415926f;
        
        float cos1 = cos(theta1), sin1 = sin(theta1);
        float cos2 = cos(theta2), sin2 = sin(theta2);
        
        glm::vec3 p1(radius * cos1, 0.0f, radius * sin1);
        glm::vec3 p2(radius * cos2, 0.0f, radius * sin2);
        
        glm::vec3 n1 = glm::normalize(glm::vec3(cos1, radius / height, sin1));
        glm::vec3 n2 = glm::normalize(glm::vec3(cos2, radius / height, sin2));
        glm::vec3 nTip = glm::normalize(glm::vec3(cos((theta1 + theta2) / 2.0f), radius / height, sin((theta1 + theta2) / 2.0f)));
        
        float u1 = (float)i / slices;
        float u2 = (float)(i + 1) / slices;
        
        vertices.push_back({tip, nTip, glm::vec2(0.5f, 1.0f)});
        vertices.push_back({p1, n1, glm::vec2(u1, 0.0f)});
        vertices.push_back({p2, n2, glm::vec2(u2, 0.0f)});
    }
    // Alt Kapak
    for (int i = 0; i < slices; ++i) {
        float theta1 = ((float)i / slices) * 2.0f * 3.1415926f;
        float theta2 = ((float)(i + 1) / slices) * 2.0f * 3.1415926f;
        float cos1 = cos(theta1), sin1 = sin(theta1);
        float cos2 = cos(theta2), sin2 = sin(theta2);
        glm::vec3 n(0.0f, -1.0f, 0.0f);
        vertices.push_back({glm::vec3(0.0f, 0.0f, 0.0f), n, glm::vec2(0.5f, 0.5f)});
        vertices.push_back({glm::vec3(radius * cos2, 0.0f, radius * sin2), n, glm::vec2(0.5f + 0.5f * cos2, 0.5f + 0.5f * sin2)});
        vertices.push_back({glm::vec3(radius * cos1, 0.0f, radius * sin1), n, glm::vec2(0.5f + 0.5f * cos1, 0.5f + 0.5f * sin1)});
    }
    return vertices;
}

// OpenGL Mesh Yükleme Yardımcıları
Mesh3D uploadMesh(const std::vector<Vertex>& vertices) {
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), &vertices[0], GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));
    glEnableVertexAttribArray(2);
    
    glBindVertexArray(0);
    return { VAO, VBO, (unsigned int)vertices.size() };
}

Mesh3D uploadRawMesh(float* vertices, int size) {
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, size, vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    
    glBindVertexArray(0);
    return { VAO, VBO, (unsigned int)(size / (8 * sizeof(float))) };
}

// --- PROSEDÜREL TEKSTÜR ÜRETECİ (Hata Önleme & Yüksek Taşınabilirlik) ---

unsigned int generateProceduralTexture(int type) {
    const int width = 256;
    const int height = 256;
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    std::vector<unsigned char> pixels;

    if (type == 1) { // 1. Tuğla Duvar (Brick)
        pixels.resize(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                bool isMortar = false;
                if (y % 32 < 3) isMortar = true; // Yatay derzler
                int brickRow = y / 32;
                int xOffset = (brickRow % 2) * 64;
                if ((x + xOffset) % 128 < 3) isMortar = true; // Dikey derzler
                
                if (isMortar) {
                    pixels[idx] = 180; pixels[idx + 1] = 180; pixels[idx + 2] = 180;
                } else {
                    float noise = (float)(rand() % 30 - 15);
                    pixels[idx] = std::clamp(165 + (int)noise, 0, 255);
                    pixels[idx + 1] = std::clamp(60 + (int)noise / 2, 0, 255);
                    pixels[idx + 2] = std::clamp(45 + (int)noise / 2, 0, 255);
                }
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
    }
    else if (type == 2) { // 2. Çatı Kiremiti (Roof)
        pixels.resize(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                float val = sin(((float)x / width) * 10.0f * 3.1415926f); // Dalga deseni
                float horizGrad = (y % 48) / 48.0f; // Üst üste binen kiremit gölgesi
                float shadow = 0.6f + 0.4f * val * (1.0f - horizGrad);
                int r = 180; int g = 55; int b = 30;
                pixels[idx] = std::clamp((int)(r * shadow), 0, 255);
                pixels[idx + 1] = std::clamp((int)(g * shadow), 0, 255);
                pixels[idx + 2] = std::clamp((int)(b * shadow), 0, 255);
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
    }
    else if (type == 3) { // 3. Ahşap Kapı / Çit (Wood)
        pixels.resize(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                float noise = sin(x * 0.1f + sin(y * 0.05f) * 3.0f) * 0.5f + 0.5f;
                int r = 100 + (int)(35 * noise);
                int g = 60 + (int)(20 * noise);
                int b = 35 + (int)(12 * noise);
                // Derz çizgileriyle tahta görünümlü yap
                if (x % 64 < 3 || y % 256 < 2) {
                    r *= 0.5f; g *= 0.5f; b *= 0.5f;
                }
                pixels[idx] = std::clamp(r, 0, 255);
                pixels[idx + 1] = std::clamp(g, 0, 255);
                pixels[idx + 2] = std::clamp(b, 0, 255);
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
    }
    else if (type == 4) { // 4. Cam Pencereler (Glass)
        pixels.resize(width * height * 4); // RGBA (Saydamlık için)
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 4;
                int r = 100; int g = 180; int b = 220; int a = 140; // Saydam Mavi
                // Çerçeve Kenarlığı (Beyaz)
                if (x < 14 || x > 242 || y < 14 || y > 242 || abs(x - 128) < 6 || abs(y - 128) < 6) {
                    r = 245; g = 245; b = 245; a = 255;
                } else {
                    // Cam yansıması (Gleam)
                    if (abs(x + y - 256) < 20 || abs(x + y - 128) < 10) {
                        r = std::clamp(r + 80, 0, 255);
                        g = std::clamp(g + 50, 0, 255);
                        b = 255;
                        a = 210;
                    }
                }
                pixels[idx] = r; pixels[idx + 1] = g; pixels[idx + 2] = b; pixels[idx + 3] = a;
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, &pixels[0]);
    }
    else if (type == 5) { // 5. Ağaç Yaprakları (Foliage)
        pixels.resize(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                float noise = (float)(rand() % 40) / 40.0f;
                int r = (int)(25 * noise);
                int g = 110 + (int)(60 * noise);
                int b = (int)(30 * noise);
                pixels[idx] = std::clamp(r, 0, 255);
                pixels[idx + 1] = std::clamp(g, 0, 255);
                pixels[idx + 2] = std::clamp(b, 0, 255);
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
    }
    else if (type == 6) { // 6. Taş Yol (Stone Pathway)
        pixels.resize(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                float noise = sin(x * 0.2f) * cos(y * 0.2f) * 0.5f + 0.5f;
                int val = 90 + (int)(60 * noise) + (rand() % 16 - 8);
                pixels[idx] = std::clamp(val, 0, 255);
                pixels[idx + 1] = std::clamp(val, 0, 255);
                pixels[idx + 2] = std::clamp(val, 0, 255);
            }
        }
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
    }

    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    return textureID;
}

// Görsel Doku Yükleyici (Çim görseli için fallback korumalı)
unsigned int loadTextureWithFallback(const char* path) {
    int w, h, c;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &c, 0);
    if (data) {
        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        GLenum fmt = (c == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
        std::cout << "Gorsel doku yuklendi: " << path << std::endl;
        return texture;
    } else {
        std::cout << "Doku yukleme basarisiz: " << path << ". Prosedurel yesil cim uretiliyor..." << std::endl;
        const int width = 256;
        const int height = 256;
        std::vector<unsigned char> pixels(width * height * 3);
        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * 3;
                float noise = (float)(rand() % 40 - 20) + sin(x * 0.1f) * cos(y * 0.1f) * 10.0f;
                pixels[idx] = std::clamp(30 + (int)noise / 2, 0, 255);    // R
                pixels[idx + 1] = std::clamp(130 + (int)noise, 0, 255);  // G
                pixels[idx + 2] = std::clamp(30 + (int)noise / 3, 0, 255); // B
            }
        }
        unsigned int textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, &pixels[0]);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        return textureID;
    }
}

// --- SHADER KAYNAK KODLARI (Blinn-Phong Aydınlatma İçerir) ---

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse;
uniform vec3 viewPos;

// Yönlü Işık (Güneş)
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform DirLight dirLight;

// Nokta Işık (Ev Kapı Lambası)
struct PointLight {
    vec3 position;
    
    float constant;
    float linear;
    float quadratic;
    
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};
uniform PointLight pointLight;
uniform bool usePointLight;

uniform float materialShininess;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir);

void main()
{
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // 1. Güneş Işığı
    vec3 result = CalcDirLight(dirLight, norm, viewDir);
    
    // 2. Bahçe/Ev Lambası (Gece/Aktifken)
    if (usePointLight) {
        result += CalcPointLight(pointLight, norm, FragPos, viewDir);
    }
    
    vec4 texColor = texture(texture_diffuse, TexCoords);
    if (texColor.a < 0.1)
        discard;
        
    FragColor = vec4(result, 1.0) * texColor;
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-light.direction);
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // Specular (Blinn-Phong)
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), materialShininess);
    
    vec3 ambient  = light.ambient;
    vec3 diffuse  = light.diffuse * diff;
    vec3 specular = light.specular * spec;
    return (ambient + diffuse + specular);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // Diffuse
    float diff = max(dot(normal, lightDir), 0.0);
    // Specular (Blinn-Phong)
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), materialShininess);
    
    // Attenuation (Işık sönümleme)
    float distance    = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + 
  			     light.quadratic * (distance * distance));    
    
    vec3 ambient  = light.ambient * attenuation;
    vec3 diffuse  = light.diffuse * diff * attenuation;
    vec3 specular = light.specular * spec * attenuation;
    return (ambient + diffuse + specular);
}
)";

// --- ETKİLEŞİM FONKSİYONLARI ---

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            mousePressed = true;
            firstMouse = true;
        } else if (action == GLFW_RELEASE) {
            mousePressed = false;
        }
    }
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (mousePressed) {
        if (firstMouse) {
            lastX = xpos;
            lastY = ypos;
            firstMouse = false;
        }

        float xoffset = xpos - lastX;
        float yoffset = lastY - ypos; // Koordinat sistemi ters
        lastX = xpos;
        lastY = ypos;

        float sensitivity = 0.25f;
        xoffset *= sensitivity;
        yoffset *= sensitivity;

        cameraYaw += xoffset;
        cameraPitch += yoffset;

        if (cameraPitch > 89.0f) cameraPitch = 89.0f;
        if (cameraPitch < -5.0f) cameraPitch = -5.0f; // Zeminin altına inmeyi önle
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    cameraRadius -= (float)yoffset * 0.4f;
    if (cameraRadius < 2.5f) cameraRadius = 2.5f;
    if (cameraRadius > 20.0f) cameraRadius = 20.0f;
}

void processInput(GLFWwindow* window, float deltaTime) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // WASD / Yön tuşlarıyla bakış odağını kaydırma (Pan)
    float speed = 2.5f * deltaTime;
    glm::vec3 front(cos(glm::radians(cameraPitch)) * sin(glm::radians(cameraYaw)), 0.0f, cos(glm::radians(cameraPitch)) * cos(glm::radians(cameraYaw)));
    front = glm::normalize(front);
    glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
        cameraTarget -= front * speed;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
        cameraTarget += front * speed;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        cameraTarget -= right * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        cameraTarget += right * speed;

    // Kamera Sablon Butonlari
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) { // Ön Görünüm
        cameraYaw = -180.0f; cameraPitch = 15.0f; cameraRadius = 7.0f; cameraTarget = glm::vec3(0.0f, 0.6f, 0.0f);
    }
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) { // Yan Görünüm (Çapraz)
        cameraYaw = -45.0f; cameraPitch = 25.0f; cameraRadius = 8.5f; cameraTarget = glm::vec3(0.0f, 0.6f, 0.0f);
    }
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) { // Kuş Bakışı
        cameraYaw = -90.0f; cameraPitch = 75.0f; cameraRadius = 10.0f; cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    }
}

// Tek seferlik tuş basışlarını yakalamak için key_callback
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        animateSun = !animateSun; // Güneş hareketini durdur/başlat
    }
    if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        usePointLight = !usePointLight; // Nokta ışığı manuel aç/kapat
    }
}

// --- SHADER PROGRAM OLUŞTURMA YARDIMCISI ---

unsigned int createProgram(const char* vSrc, const char* fSrc) {
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vSrc, NULL);
    glCompileShader(vs);
    int success;
    char infoLog[512];
    glGetShaderiv(vs, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vs, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fSrc, NULL);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fs, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(prog, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return prog;
}

// --- FREETYPE METİN YAZMA (HUD) ---

void RenderText(unsigned int shader, std::string text, float x, float y, float scale, glm::vec3 color, glm::mat4 proj) {
    glUseProgram(shader);
    glUniform3f(glGetUniformLocation(shader, "textColor"), color.x, color.y, color.z);
    glUniformMatrix4fv(glGetUniformLocation(shader, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(textVAO);
    for (auto c : text) {
        Character ch = Characters[c];
        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale;
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;
        float v[6][4] = {
            { xpos,     ypos + h,   0.0f, 0.0f },
            { xpos,     ypos,       0.0f, 1.0f },
            { xpos + w, ypos,       1.0f, 1.0f },
            { xpos,     ypos + h,   0.0f, 0.0f },
            { xpos + w, ypos,       1.0f, 1.0f },
            { xpos + w, ypos + h,   1.0f, 0.0f }
        };
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(v), v);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        x += (ch.Advance >> 6) * scale;
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// --- MAIN FONKSİYON ---

int main() {
    // 1. GLFW ve GLAD Kurulumu
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Realistic 3D House Scene - OpenGL Project", NULL, NULL);
    if (!window) {
        std::cout << "GLFW Penceresi olusturulamadi!" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, [](GLFWwindow*, int width, int height) {
        glViewport(0, 0, width, height);
    });

    // Callbacks
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetKeyCallback(window, key_callback);

    // GLAD yükleme
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "GLAD yuklenemedi!" << std::endl;
        return -1;
    }

    // OpenGL Ayarları
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 2. Shader Kurulumları
    Shader sceneShader(vertexShaderSource, fragmentShaderSource);
    unsigned int textShader = createProgram(
        R"(#version 330 core
        layout (location = 0) in vec4 vertex;
        out vec2 TexCoords;
        uniform mat4 projection;
        void main() {
            gl_Position = projection * vec4(vertex.xy, 0.0, 1.0);
            TexCoords = vertex.zw;
        })",
        R"(#version 330 core
        in vec2 TexCoords;
        out vec4 color;
        uniform sampler2D text;
        uniform vec3 textColor;
        void main() {
            vec4 sampled = vec4(1.0, 1.0, 1.0, texture(text, TexCoords).r);
            color = vec4(textColor, 1.0) * sampled;
        })"
    );

    // 3. FreeType Yazı Tipi Yükleme (Windows standardı Arial)
    FT_Library ft;
    if (!FT_Init_FreeType(&ft)) {
        FT_Face face;
        if (!FT_New_Face(ft, "C:/Windows/Fonts/arial.ttf", 0, &face)) {
            FT_Set_Pixel_Sizes(face, 0, 24);
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            for (unsigned char c = 0; c < 128; c++) {
                if (FT_Load_Char(face, c, FT_LOAD_RENDER)) continue;
                unsigned int texture;
                glGenTextures(1, &texture);
                glBindTexture(GL_TEXTURE_2D, texture);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, face->glyph->bitmap.width, face->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                Characters[c] = { texture, glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows), glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top), (unsigned int)face->glyph->advance.x };
            }
            FT_Done_Face(face);
        }
        FT_Done_FreeType(ft);
    }

    // HUD Text Buffer Ayarları
    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);
    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);

    // 4. Geometrik Modellerin OpenGL'e Yüklenmesi
    Mesh3D cubeMesh = uploadRawMesh(cubeVertices, sizeof(cubeVertices));
    Mesh3D prismMesh = uploadRawMesh(prismVertices, sizeof(prismVertices));
    
    // Ağaç geometrileri (slices = 16)
    Mesh3D trunkMesh = uploadMesh(generateCylinder(0.12f, 1.0f, 16));
    Mesh3D foliageMesh = uploadMesh(generateCone(0.55f, 1.0f, 16));

    // 5. Tekstürlerin Yüklenmesi
    unsigned int grassTex = loadTextureWithFallback("Resources/grass.png");
    unsigned int brickTex = generateProceduralTexture(1);
    unsigned int roofTex  = generateProceduralTexture(2);
    unsigned int woodTex  = generateProceduralTexture(3);
    unsigned int glassTex = generateProceduralTexture(4);
    unsigned int leafTex  = generateProceduralTexture(5);
    unsigned int stoneTex = generateProceduralTexture(6);

    // 6. Zaman Takibi ve Ana Çevrim
    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    glm::mat4 textProjection = glm::ortho(0.0f, 1280.0f, 0.0f, 720.0f);

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Girdileri işle
        processInput(window, deltaTime);

        // Güneş Açısı Güncelleme (Gün/Gece Döngüsü)
        if (animateSun) {
            sunAngle += deltaTime * 1.0f; // Saniyede 1 derece dönüş (Tam döngü 6 dakika sürer)
            if (sunAngle >= 360.0f) sunAngle -= 360.0f;
        }

        // Gün/Gece döngüsüne göre arka plan rengini (Sky Color) ayarla
        float sunRad = glm::radians(sunAngle);
        float sunHeight = sin(sunRad); // -1.0 ile 1.0 arası

        glm::vec3 skyColor;
        glm::vec3 sunColor;
        glm::vec3 sunDir = glm::normalize(glm::vec3(cos(sunRad), sunHeight, 0.2f));

        if (sunHeight > 0.1f) { // Gündüz
            float blend = std::min(sunHeight / 0.5f, 1.0f);
            skyColor = glm::mix(glm::vec3(0.7f, 0.45f, 0.3f), glm::vec3(0.53f, 0.81f, 0.92f), blend); // Şafak/Gündüz geçişi
            sunColor = glm::mix(glm::vec3(1.0f, 0.6f, 0.3f), glm::vec3(1.0f, 1.0f, 0.9f), blend);
        } else if (sunHeight > -0.1f) { // Alacakaranlık
            float blend = (sunHeight + 0.1f) / 0.2f;
            skyColor = glm::mix(glm::vec3(0.05f, 0.05f, 0.15f), glm::vec3(0.7f, 0.45f, 0.3f), blend);
            sunColor = glm::mix(glm::vec3(0.2f, 0.1f, 0.1f), glm::vec3(1.0f, 0.4f, 0.2f), blend);
        } else { // Gece
            skyColor = glm::vec3(0.01f, 0.01f, 0.04f);
            sunColor = glm::vec3(0.05f, 0.05f, 0.12f); // Zayıf ay ışığı
        }

        glClearColor(skyColor.r, skyColor.g, skyColor.b, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 3D Çizim Modu
        glEnable(GL_DEPTH_TEST);
        sceneShader.use();

        // Kamera Matrisleri
        float camX = cameraTarget.x + cameraRadius * cos(glm::radians(cameraPitch)) * sin(glm::radians(cameraYaw));
        float camY = cameraTarget.y + cameraRadius * sin(glm::radians(cameraPitch));
        float camZ = cameraTarget.z + cameraRadius * cos(glm::radians(cameraPitch)) * cos(glm::radians(cameraYaw));
        glm::vec3 cameraPos(camX, camY, camZ);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f));

        sceneShader.use();
        glUniformMatrix4fv(glGetUniformLocation(sceneShader.ID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(sceneShader.ID, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "viewPos"), 1, glm::value_ptr(cameraPos));

        // Aydınlatma Üniformlarını Tanımla
        // 1. Yönlü Işık (Güneş / Ay)
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "dirLight.direction"), 1, glm::value_ptr(sunDir));
        
        glm::vec3 dirAmbient = skyColor * 0.4f;
        glm::vec3 dirDiffuse = sunColor * std::max(sunHeight, 0.05f);
        glm::vec3 dirSpecular = sunColor * std::max(sunHeight, 0.0f) * 0.5f;
        
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "dirLight.ambient"), 1, glm::value_ptr(dirAmbient));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "dirLight.diffuse"), 1, glm::value_ptr(dirDiffuse));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "dirLight.specular"), 1, glm::value_ptr(dirSpecular));

        // 2. Nokta Işık (Ev Kapı Üstü Lambası)
        glm::vec3 pLightPos(0.0f, 1.25f, 1.35f); // Kapının hemen önü ve üstü
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "pointLight.position"), 1, glm::value_ptr(pLightPos));
        
        // Işık Sönümleme Katsayıları
        glUniform1f(glGetUniformLocation(sceneShader.ID, "pointLight.constant"), 1.0f);
        glUniform1f(glGetUniformLocation(sceneShader.ID, "pointLight.linear"), 0.35f);
        glUniform1f(glGetUniformLocation(sceneShader.ID, "pointLight.quadratic"), 0.44f);
        
        // Sarı Sıcak Işık Rengi
        glm::vec3 pLightColor(1.0f, 0.82f, 0.45f);
        
        // Gece olunca lamba otomatik daha da parlasın veya manuel kapatılmadıysa
        bool nightActive = (sunHeight <= 0.1f);
        bool lightOn = usePointLight && (nightActive || usePointLight);
        glUniform1i(glGetUniformLocation(sceneShader.ID, "usePointLight"), lightOn ? 1 : 0);

        glm::vec3 pLightAmbient = pLightColor * 0.15f;
        glm::vec3 pLightDiffuse = pLightColor * 0.85f;
        glm::vec3 pLightSpecular = pLightColor * 1.0f;
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "pointLight.ambient"), 1, glm::value_ptr(pLightAmbient));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "pointLight.diffuse"), 1, glm::value_ptr(pLightDiffuse));
        glUniform3fv(glGetUniformLocation(sceneShader.ID, "pointLight.specular"), 1, glm::value_ptr(pLightSpecular));

        int modelLoc = glGetUniformLocation(sceneShader.ID, "model");
        int shininessLoc = glGetUniformLocation(sceneShader.ID, "materialShininess");

        // Çizim Helper Lambda
        auto drawObject = [&](Mesh3D& mesh, unsigned int tex, glm::mat4 modelMatrix, float shininess) {
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelMatrix));
            glUniform1f(shininessLoc, shininess);
            glBindTexture(GL_TEXTURE_2D, tex);
            glBindVertexArray(mesh.VAO);
            glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
        };

        // --- SAHNE OBJELERİNİN ÇİZİMİ ---

        // 1. ZEMİN (Çim)
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.05f, 0.0f));
        model = glm::scale(model, glm::vec3(16.0f, 0.1f, 16.0f));
        drawObject(cubeMesh, grassTex, model, 16.0f); // Düşük shininess (parlama yapmasın)

        // 2. EV ANA GÖVDESİ (Tuğla Duvarlar)
        glm::mat4 houseModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.6f, 0.0f));
        houseModel = glm::scale(houseModel, glm::vec3(2.0f, 1.2f, 2.4f)); // Genişlik, Yükseklik, Derinlik
        drawObject(cubeMesh, brickTex, houseModel, 8.0f);

        // 3. EVİN ÇATISI (Üçgen Kiremit Prizma)
        // Çatı duvarlardan biraz taşmalı (overhang)
        glm::mat4 roofModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 1.2f, 0.0f));
        roofModel = glm::scale(roofModel, glm::vec3(2.2f, 0.8f, 2.6f));
        drawObject(prismMesh, roofTex, roofModel, 32.0f); // Kiremit parlaması

        // 4. KAPI (Ahşap)
        // Evin önü Z = 1.2'dir (derinlik 2.4 / 2). Z-fighting'i önlemek için çok az öne alıyoruz (1.201)
        glm::mat4 doorModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.42f, 1.202f));
        doorModel = glm::scale(doorModel, glm::vec3(0.55f, 0.85f, 0.02f));
        drawObject(cubeMesh, woodTex, doorModel, 16.0f);

        // 5. PENCERELER (Cam - Saydamlık Etkin)
        glEnable(GL_BLEND);
        // Ön Pencere (Kapının sağında)
        glm::mat4 winFrontModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.55f, 0.7f, 1.202f));
        winFrontModel = glm::scale(winFrontModel, glm::vec3(0.45f, 0.45f, 0.02f));
        drawObject(cubeMesh, glassTex, winFrontModel, 128.0f); // Yüksek cam parlaması

        // Sol Yan Pencere
        glm::mat4 winLeftModel = glm::translate(glm::mat4(1.0f), glm::vec3(1.002f, 0.75f, 0.0f));
        winLeftModel = glm::scale(winLeftModel, glm::vec3(0.02f, 0.5f, 0.7f));
        drawObject(cubeMesh, glassTex, winLeftModel, 128.0f);

        // Sağ Yan Pencere
        glm::mat4 winRightModel = glm::translate(glm::mat4(1.0f), glm::vec3(-1.002f, 0.75f, 0.0f));
        winRightModel = glm::scale(winRightModel, glm::vec3(0.02f, 0.5f, 0.7f));
        drawObject(cubeMesh, glassTex, winRightModel, 128.0f);

        // 6. BAHÇE ELEMANLARI (Ağaçlar)
        // Ağaç çizen fonksiyon yardımı
        auto drawTree = [&](glm::vec3 pos) {
            // Gövde (Bark)
            glm::mat4 tModel = glm::translate(glm::mat4(1.0f), pos);
            tModel = glm::scale(tModel, glm::vec3(1.0f, 0.8f, 1.0f)); // Boyutlandırma
            drawObject(trunkMesh, woodTex, tModel, 4.0f);
            
            // Yaprak Alt Koni (Foliage)
            glm::mat4 fModel1 = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, 0.6f, 0.0f));
            fModel1 = glm::scale(fModel1, glm::vec3(1.0f, 0.9f, 1.0f));
            drawObject(foliageMesh, leafTex, fModel1, 8.0f);
            
            // Yaprak Üst Koni (Foliage)
            glm::mat4 fModel2 = glm::translate(glm::mat4(1.0f), pos + glm::vec3(0.0f, 1.2f, 0.0f));
            fModel2 = glm::scale(fModel2, glm::vec3(0.75f, 0.75f, 0.75f));
            drawObject(foliageMesh, leafTex, fModel2, 8.0f);
        };

        drawTree(glm::vec3(3.5f, 0.0f, 3.5f));
        drawTree(glm::vec3(-3.8f, 0.0f, -2.8f));
        drawTree(glm::vec3(-4.0f, 0.0f, 3.2f));
        drawTree(glm::vec3(4.2f, 0.0f, -3.5f));

        // 7. TAŞ YOL (Pathway)
        // Kapıdan bahçe ucuna kadar giden taş karolar
        for (int i = 0; i < 5; ++i) {
            float zPos = 1.6f + i * 0.7f;
            glm::mat4 pathModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.005f, zPos));
            pathModel = glm::scale(pathModel, glm::vec3(0.6f, 0.01f, 0.45f));
            drawObject(cubeMesh, stoneTex, pathModel, 16.0f);
        }

        // 8. AHŞAP ÇİTLER (Fence)
        // Evin çevresine ahşap çit blokları yerleştirme
        auto drawFenceSegment = [&](glm::vec3 pos, float rotY) {
            glm::mat4 baseM = glm::translate(glm::mat4(1.0f), pos);
            baseM = glm::rotate(baseM, glm::radians(rotY), glm::vec3(0.0f, 1.0f, 0.0f));
            
            // Dikey sol direk
            glm::mat4 p1 = glm::scale(glm::translate(baseM, glm::vec3(-0.35f, 0.25f, 0.0f)), glm::vec3(0.04f, 0.5f, 0.04f));
            drawObject(cubeMesh, woodTex, p1, 4.0f);
            
            // Dikey sağ direk
            glm::mat4 p2 = glm::scale(glm::translate(baseM, glm::vec3(0.35f, 0.25f, 0.0f)), glm::vec3(0.04f, 0.5f, 0.04f));
            drawObject(cubeMesh, woodTex, p2, 4.0f);
            
            // Yatay üst çıta
            glm::mat4 r1 = glm::scale(glm::translate(baseM, glm::vec3(0.0f, 0.38f, 0.0f)), glm::vec3(0.74f, 0.03f, 0.02f));
            drawObject(cubeMesh, woodTex, r1, 4.0f);
            
            // Yatay alt çıta
            glm::mat4 r2 = glm::scale(glm::translate(baseM, glm::vec3(0.0f, 0.16f, 0.0f)), glm::vec3(0.74f, 0.03f, 0.02f));
            drawObject(cubeMesh, woodTex, r2, 4.0f);
            
            // İnce dikey parmaklıklar (5 adet)
            for (int k = -2; k <= 2; ++k) {
                glm::mat4 picket = glm::scale(glm::translate(baseM, glm::vec3(k * 0.14f, 0.25f, 0.01f)), glm::vec3(0.03f, 0.42f, 0.015f));
                drawObject(cubeMesh, woodTex, picket, 4.0f);
            }
        };

        // Arka Sınır Çitleri
        for (float x = -6.5f; x <= 6.5f; x += 0.8f) {
            drawFenceSegment(glm::vec3(x, 0.0f, -6.5f), 0.0f);
        }
        // Sol Sınır Çitleri
        for (float z = -5.7f; z <= 6.5f; z += 0.8f) {
            drawFenceSegment(glm::vec3(-6.5f, 0.0f, z), 90.0f);
        }
        // Sağ Sınır Çitleri
        for (float z = -5.7f; z <= 6.5f; z += 0.8f) {
            drawFenceSegment(glm::vec3(6.5f, 0.0f, z), 90.0f);
        }
        // Ön Sınır Çitleri (Kapı girişi için ortada boşluk bırakarak)
        for (float x = -6.5f; x <= -1.0f; x += 0.8f) {
            drawFenceSegment(glm::vec3(x, 0.0f, 6.5f), 0.0f);
        }
        for (float x = 1.0f; x <= 6.5f; x += 0.8f) {
            drawFenceSegment(glm::vec3(x, 0.0f, 6.5f), 0.0f);
        }

        // 9. NOKTA IŞIK EMISIF BULB (Lamba Nesnesi)
        // Işık kaynağının yerini görselleştiren parlayan küçük küremsi kutu
        if (lightOn) {
            glm::mat4 lampModel = glm::translate(glm::mat4(1.0f), pLightPos);
            lampModel = glm::scale(lampModel, glm::vec3(0.08f, 0.08f, 0.08f));
            // Işıktan etkilenmeden parlaması için yüksek emissive taklidi yapıyoruz (specular sıfır, ambient sarı)
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(lampModel));
            glUniform1f(shininessLoc, 1.0f);
            glBindTexture(GL_TEXTURE_2D, glassTex);
            glBindVertexArray(cubeMesh.VAO);
            glDrawArrays(GL_TRIANGLES, 0, cubeMesh.vertexCount);
        }

        // --- 10. HUD METİN KATMANINI ÇİZ ---
        glDisable(GL_DEPTH_TEST); // Derinlik testini kapatarak metni her şeyin üstüne çiziyoruz
        
        // Üst Başlık (Altın Sarısı)
        RenderText(textShader, "3D MINI EV SAHNESI - BILGISAYAR GRAFIKLERI PROJESI", 20.0f, 680.0f, 0.85f, glm::vec3(1.0f, 0.84f, 0.0f), textProjection);
        
        // Sistem Durumu
        std::string modeText = "Zaman: " + std::string(nightActive ? "GECE" : "GUNDUZ") + " (Gunes Acisi: " + std::to_string((int)sunAngle) + " deg)";
        RenderText(textShader, modeText, 20.0f, 645.0f, 0.65f, glm::vec3(1.0f, 1.0f, 1.0f), textProjection);

        std::string lightText = "Kapi Lambasi: " + std::string(lightOn ? "ACIK" : "KAPALI");
        RenderText(textShader, lightText, 20.0f, 615.0f, 0.65f, lightOn ? glm::vec3(0.2f, 1.0f, 0.2f) : glm::vec3(1.0f, 0.3f, 0.3f), textProjection);

        // Kullanım Kılavuzu (Sol Alt)
        RenderText(textShader, "KONTROLLER:", 20.0f, 180.0f, 0.65f, glm::vec3(1.0f, 0.84f, 0.0f), textProjection);
        RenderText(textShader, "- Sol Tik & Surukle: Kamera etrafinda donme (Orbit)", 20.0f, 150.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);
        RenderText(textShader, "- Fare Tekerlegi: Yakinlasma / Uzaklasma (Zoom)", 20.0f, 125.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);
        RenderText(textShader, "- W-A-S-D / Yon Tuslari: Bakis merkezini kaydirma (Pan)", 20.0f, 100.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);
        RenderText(textShader, "- SPACE: Gunes animasyonunu Durdur/Baslat", 20.0f, 75.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);
        RenderText(textShader, "- T Tusu: Kapi lambasini Manuel Ac/Kapat", 20.0f, 50.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);
        RenderText(textShader, "- 1, 2, 3: Kamera Sablonlari (On, Yan, Kus Bakisi)", 20.0f, 25.0f, 0.55f, glm::vec3(0.9f, 0.9f, 0.9f), textProjection);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Bellek Temizliği
    glDeleteVertexArrays(1, &cubeMesh.VAO);
    glDeleteBuffers(1, &cubeMesh.VBO);
    glDeleteVertexArrays(1, &prismMesh.VAO);
    glDeleteBuffers(1, &prismMesh.VBO);
    glDeleteVertexArrays(1, &trunkMesh.VAO);
    glDeleteBuffers(1, &trunkMesh.VBO);
    glDeleteVertexArrays(1, &foliageMesh.VAO);
    glDeleteBuffers(1, &foliageMesh.VBO);
    glDeleteVertexArrays(1, &textVAO);
    glDeleteBuffers(1, &textVBO);

    glfwTerminate();
    return 0;
}
