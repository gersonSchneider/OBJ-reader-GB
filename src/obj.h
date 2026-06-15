#ifndef OBJ_H
#define OBJ_H

#include <vector>
#include <string>
#include <glad/glad.h>
#include <glm/glm.hpp>

struct Vec3 {
    float x, y, z;
};

struct Vec2 {
    float u, v;
};

struct Vertex {
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
};

struct Material {
    std::string name;
    glm::vec3 ka;
    glm::vec3 kd;
    glm::vec3 ks;
    float q;
    unsigned int textureID;
    Material() : ka(0.2f), kd(0.8f), ks(0.5f), q(32.0f), textureID(0) {}
};

class Mesh {
public:
    GLuint VAO = 0;
    GLuint VBO = 0;
    std::vector<Vertex> vertices;
    Material material;

    void setup() {
        if (vertices.empty()) return;

        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        glBufferData(GL_ARRAY_BUFFER,
                     vertices.size() * sizeof(Vertex),
                     vertices.data(),
                     GL_STATIC_DRAW);


        // Utilizei IA aqui pois não consegui arrumar problema de stride  vvvvvvv
        // 1. Posição (Location 0) - ocupa 3 floats
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);

        // 2. Normal (Location 1) - ocupa 3 floats, começa após os 3 da posição
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
        glEnableVertexAttribArray(1);

        // 3. Textura (Location 2) - ocupa 2 floats, começa após 3(pos) + 3(normal) = 6 floats
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
        glEnableVertexAttribArray(2);
        glBindVertexArray(0);
    }

    void draw() {
        if (VAO == 0) return;
        glBindVertexArray(VAO);
        glDrawArrays(GL_TRIANGLES, 0, vertices.size());
        glBindVertexArray(0);
    }
};

class Object3D {
public:
    std::vector<Mesh> meshes;

    Vec3 position = {0.0f, 0.0f, 0.0f};
    Vec3 rotation = {0.0f, 0.0f, 0.0f};
    Vec3 scale    = {1.0f, 1.0f, 1.0f};

    void draw() {
        for (size_t i = 0; i < meshes.size(); ++i) {
            meshes[i].draw();
        }
    }
};

Object3D loadOBJ(const std::string& path);

#endif