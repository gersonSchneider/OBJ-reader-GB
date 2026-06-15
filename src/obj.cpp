#include "obj.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

unsigned int loadTexture(const std::string& path) {
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrComponents, 4);
    
    if (data) {
        glBindTexture(GL_TEXTURE_2D, textureID);
        
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cerr << "[AVISO] Falha ao carregar textura PNG/JPG no caminho: " << path << std::endl;
        stbi_image_free(data);
        return 0;
    }

    return textureID;
}

std::map<std::string, Material> loadMTL(const std::string& path) {
    std::map<std::string, Material> materials;
    std::ifstream file(path);

    if (!file.is_open()) {
        std::cerr << "[AVISO] Arquivo de material nao encontrado: " << path << std::endl;
        return materials;
    }

    std::string line;
    std::string currentMatName = "";
    Material currentMat = {};

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::stringstream ss(line);
        std::string type;
        ss >> type;

        if (type == "newmtl") {
            if (!currentMatName.empty()) {
                materials[currentMatName] = currentMat;
            }
            ss >> currentMatName;
            currentMat = Material();
            currentMat.name = currentMatName;
            currentMat.ka = {0.2f, 0.2f, 0.2f};
            currentMat.kd = {0.8f, 0.8f, 0.8f};
            currentMat.ks = {0.0f, 0.0f, 0.0f};
            currentMat.q = 32.0f;
            currentMat.textureID = 0;
        }
        else if (type == "Ka") {
            ss >> currentMat.ka.x >> currentMat.ka.y >> currentMat.ka.z;
        }
        else if (type == "Kd") {
            ss >> currentMat.kd.x >> currentMat.kd.y >> currentMat.kd.z;
        }
        else if (type == "Ks") {
            ss >> currentMat.ks.x >> currentMat.ks.y >> currentMat.ks.z;
        }
        else if (type == "Ns") {
            ss >> currentMat.q;
        }
        else if (type == "map_Kd") {
            std::string texturePath;
            ss >> texturePath;
            std::cout << "[INFO] Carregando imagem de textura: " << texturePath << std::endl;
            currentMat.textureID = loadTexture(texturePath);
        }
    }

    if (!currentMatName.empty()) {
        materials[currentMatName] = currentMat;
    }

    return materials;
}

Object3D loadOBJ(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Erro ao abrir OBJ: " << path << std::endl;
        return Object3D();
    }

    std::vector<Vec3> temp_positions;
    std::vector<Vec3> temp_normals;
    std::vector<Vec2> temp_uvs;
    std::map<std::string, Material> materials;

    Object3D obj;
    std::string line;

    Mesh currentMesh;
    bool hasActiveMesh = false;
    Material currentMaterial;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::stringstream ss(line);
        std::string type;
        ss >> type;

        if (type == "mtllib") {
            std::string mtlFile;
            ss >> mtlFile;
            materials = loadMTL(mtlFile);
        }
        else if (type == "v") {
            Vec3 v;
            ss >> v.x >> v.y >> v.z;
            temp_positions.push_back(v);
        }
        else if (type == "vt") {
            Vec2 vt;
            ss >> vt.u >> vt.v;
            temp_uvs.push_back(vt);
        }
        else if (type == "vn") {
            Vec3 vn;
            ss >> vn.x >> vn.y >> vn.z;
            temp_normals.push_back(vn);
        }
        else if (type == "g" || type == "o" || type == "usemtl") {
            if (hasActiveMesh && !currentMesh.vertices.empty()) {
                currentMesh.setup();
                obj.meshes.push_back(currentMesh);
            }

            if (type == "usemtl") {
                std::string matName;
                ss >> matName;
                if (materials.find(matName) != materials.end()) {
                    currentMaterial = materials[matName];
                }
            }

            currentMesh = Mesh();
            currentMesh.material = currentMaterial;
            hasActiveMesh = true;
        }
        else if (type == "f") {
            if (!hasActiveMesh) {
                currentMesh = Mesh();
                currentMesh.material = currentMaterial;
                hasActiveMesh = true;
            }

            for (int i = 0; i < 3; i++) {
                std::string vertexStr;
                ss >> vertexStr;
                if (vertexStr.empty()) continue;

                int pIdx = 0, tIdx = 0, nIdx = 0;
                
                size_t doubleSlash = vertexStr.find("//");
                if (doubleSlash != std::string::npos) {
                    vertexStr.replace(doubleSlash, 2, " 0 ");
                }

                for (char& c : vertexStr) {
                    if (c == '/') c = ' ';
                }

                std::stringstream vertexSS(vertexStr);
                vertexSS >> pIdx;
                
                if (vertexSS >> tIdx) {
                    vertexSS >> nIdx;
                }

                Vertex v = {};
                
                if (pIdx > 0 && pIdx <= (int)temp_positions.size()) {
                    v.px = temp_positions[pIdx - 1].x;
                    v.py = temp_positions[pIdx - 1].y;
                    v.pz = temp_positions[pIdx - 1].z;
                }

                if (tIdx > 0 && tIdx <= (int)temp_uvs.size()) {
                    v.u = temp_uvs[tIdx - 1].u;
                    v.v = temp_uvs[tIdx - 1].v;
                }

                if (nIdx > 0 && nIdx <= (int)temp_normals.size()) {
                    v.nx = temp_normals[nIdx - 1].x;
                    v.ny = temp_normals[nIdx - 1].y;
                    v.nz = temp_normals[nIdx - 1].z;
                }

                currentMesh.vertices.push_back(v);
            }
        }
    }

    if (hasActiveMesh && !currentMesh.vertices.empty()) {
        currentMesh.setup();
        obj.meshes.push_back(currentMesh);
    }

    return obj;
}