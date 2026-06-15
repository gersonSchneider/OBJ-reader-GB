#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <map>
#include <cmath>

#include "obj.h" 

struct SceneObject {
    Object3D model;             
    glm::vec3 position;         
    glm::vec3 rotation;         
    glm::vec3 scale;            
    std::string animType;       
    float animSpeed;            

    std::vector<glm::vec3> bezierPoints; 
    float bezierT;                       

    SceneObject(Object3D m, glm::vec3 p, glm::vec3 r, glm::vec3 s, std::string aType = "none", float aSpeed = 0.0f)
        : model(m), position(p), rotation(r), scale(s), animType(aType), animSpeed(aSpeed), bezierT(0.0f) {}
};

glm::vec3 cameraPos   = glm::vec3(0.0f, 0.0f, 3.0f); 
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f, 1.0f, 0.0f);

float deltaTime = 0.0f; 
float lastFrame = 0.0f; 

int selectedIndex = 0;       
bool showWireframe = false;  
bool isPerspective = true;

bool keyWasPressed = false;
bool pWasPressed   = false;
bool gWasPressed   = false;

float lastX = 400.0f, lastY = 300.0f;
float yaw = -90.0f;
float pitch = 0.0f;
bool firstMouse = true;

bool loadSceneConfig(const std::string& path, 
                     std::vector<SceneObject>& outScene, 
                     glm::vec3& outCamPos, glm::vec3& outCamFront,
                     glm::vec3& outLightPos, glm::vec3& outLightColor) {
    
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[ERRO] Nao foi possivel abrir o arquivo de cena: " << path << std::endl;
        return false;
    }

    std::map<std::string, Object3D> loadedModels; 
    std::string line;

    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue; 

        std::stringstream ss(line);
        std::string command;
        if (!(ss >> command)) continue;

        if (command == "camera") {
            ss >> outCamPos.x >> outCamPos.y >> outCamPos.z;
            ss >> outCamFront.x >> outCamFront.y >> outCamFront.z;
            outCamFront = glm::normalize(outCamFront);
        }
        else if (command == "light") {
            ss >> outLightPos.x >> outLightPos.y >> outLightPos.z;
            ss >> outLightColor.x >> outLightColor.g >> outLightColor.b;
        }
        else if (command == "model_def") {
            std::string modelId, objPath;
            ss >> modelId >> objPath;
            std::cout << "[INFO] Carregando geometria de: " << objPath << std::endl;
            loadedModels[modelId] = loadOBJ(objPath); 
        }
        else if (command == "object") {
            std::string modelId;
            glm::vec3 pos, rot, scl;
            std::string animType = "none";
            float animSpeed = 0.0f;

            ss >> modelId >> pos.x >> pos.y >> pos.z >> rot.x >> rot.y >> rot.z >> scl.x >> scl.y >> scl.z;
            if (ss >> animType) { ss >> animSpeed; }

            if (loadedModels.find(modelId) != loadedModels.end()) {
                outScene.push_back(SceneObject(loadedModels[modelId], pos, rot, scl, animType, animSpeed));
            } else {
                std::cerr << "[AVISO] Modelo '" << modelId << "' nao foi definido previamente no TXT.\n";
            }
        }
        else if (command == "bezier_points") {
            std::string modelId;
            if (ss >> modelId) {
                glm::vec3 p0, p1, p2, p3;
                if (ss >> p0.x >> p0.y >> p0.z >> p1.x >> p1.y >> p1.z >> p2.x >> p2.y >> p2.z >> p3.x >> p3.y >> p3.z) {
                    for (auto& obj : outScene) {
                        if (obj.animType == "bezier" && obj.bezierPoints.empty()) {
                            obj.bezierPoints.push_back(p0);
                            obj.bezierPoints.push_back(p1);
                            obj.bezierPoints.push_back(p2);
                            obj.bezierPoints.push_back(p3);
                            break;
                        }
                    }
                }
            }
        }
    }
    return true;
}

std::string readShaderFile(const char* filePath) {
    std::ifstream shaderFile(filePath);
    std::stringstream shaderStream;
    shaderStream << shaderFile.rdbuf();
    return shaderStream.str();
}

GLuint createShaderProgram(const char* vertPath, const char* fragPath) {
    std::string vertCode = readShaderFile(vertPath);
    std::string fragCode = readShaderFile(fragPath);
    const char* vShaderCode = vertCode.c_str();
    const char* fShaderCode = fragCode.c_str();

    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw   += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

    cameraFront = glm::normalize(front);
}

int main() {
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "Diorama 3D - OpenGL", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glViewport(0, 0, 800, 600);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    std::vector<SceneObject> scene;
    glm::vec3 lightPos;
    glm::vec3 lightColor;

    if (!loadSceneConfig("cena.txt", scene, cameraPos, cameraFront, lightPos, lightColor)) {
        return -1;
    }

    GLuint shaderProgram = createShaderProgram("shader.vert", "shader.frag");

    GLint modelLoc      = glGetUniformLocation(shaderProgram, "model");
    GLint viewLoc       = glGetUniformLocation(shaderProgram, "view");
    GLint projLoc       = glGetUniformLocation(shaderProgram, "projection");
    GLint lightPosLoc   = glGetUniformLocation(shaderProgram, "lightPos");
    GLint lightColorLoc = glGetUniformLocation(shaderProgram, "lightColor");
    GLint viewPosLoc    = glGetUniformLocation(shaderProgram, "viewPos");
    GLint kaLoc         = glGetUniformLocation(shaderProgram, "ka");
    GLint kdLoc         = glGetUniformLocation(shaderProgram, "kd");
    GLint ksLoc         = glGetUniformLocation(shaderProgram, "ks");
    GLint qLoc          = glGetUniformLocation(shaderProgram, "q");

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
            if (!keyWasPressed) {
                selectedIndex = (selectedIndex + 1) % scene.size();
                keyWasPressed = true;
            }
        } else {
            keyWasPressed = false;
        }

        if (glfwGetKey(window, GLFW_KEY_P) == GLFW_PRESS) {
            if (!pWasPressed) {
                isPerspective = !isPerspective;
                pWasPressed = true;
            }
        } else {
            pWasPressed = false;
        }

        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS) {
            if (!gWasPressed) {
                showWireframe = !showWireframe;
                gWasPressed = true;
            }
        } else {
            gWasPressed = false;
        }

        float cameraSpeed = 2.5f * deltaTime;
        float rotSpeed    = deltaTime * 100.0f;
        float scaleSpeed  = deltaTime * 1.0f;

        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            cameraPos += cameraSpeed * cameraFront;

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            cameraPos -= cameraSpeed * cameraFront;

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;

        SceneObject &obj = scene[selectedIndex];

        if (glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS) {
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                obj.position.y += cameraSpeed;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                obj.position.y -= cameraSpeed;
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                obj.position.x -= cameraSpeed;
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                obj.position.x += cameraSpeed;
        }

        if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                obj.rotation.y += rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                obj.rotation.x += rotSpeed;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                obj.rotation.z += rotSpeed;
        }

        else if (glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS) {
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                obj.scale.y += scaleSpeed;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                obj.scale.y -= scaleSpeed;
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                obj.scale.x -= scaleSpeed;
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                obj.scale.x += scaleSpeed;
            if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
                obj.scale.z += scaleSpeed;
            if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
                obj.scale.z -= scaleSpeed;

            if (glfwGetKey(window, GLFW_KEY_KP_ADD) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS)
                obj.scale += glm::vec3(scaleSpeed);

            if (glfwGetKey(window, GLFW_KEY_KP_SUBTRACT) == GLFW_PRESS ||
                glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS)
                obj.scale -= glm::vec3(scaleSpeed);

            if (obj.scale.x < 0.01f) obj.scale.x = 0.01f;
            if (obj.scale.y < 0.01f) obj.scale.y = 0.01f;
            if (obj.scale.z < 0.01f) obj.scale.z = 0.01f;
        }

        glUseProgram(shaderProgram);

        glm::mat4 projection;
        if (isPerspective) {
            projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);
        } else {
            projection = glm::ortho(-4.0f, 4.0f, -3.0f, 3.0f, 0.1f, 100.0f);
        }
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

        glUniform3f(lightPosLoc, lightPos.x, lightPos.y, lightPos.z);
        glUniform3f(lightColorLoc, lightColor.x, lightColor.y, lightColor.z);
        glUniform3f(viewPosLoc, cameraPos.x, cameraPos.y, cameraPos.z);

        GLint hasTexLoc = glGetUniformLocation(shaderProgram, "hasTexture");

        for (size_t i = 0; i < scene.size(); i++) {

            if (scene[i].animType == "spin_y") {
                scene[i].rotation.y += scene[i].animSpeed * deltaTime;
                if (scene[i].rotation.y > 360.0f) scene[i].rotation.y -= 360.0f;
            }
            else if (scene[i].animType == "float_y") {
                scene[i].position.y = std::sin(glfwGetTime() * scene[i].animSpeed) * 0.5f;
            }
            else if (scene[i].animType == "bezier" && scene[i].bezierPoints.size() == 4) {
                scene[i].bezierT += scene[i].animSpeed * deltaTime;
                if (scene[i].bezierT > 1.0f) scene[i].bezierT = 0.0f;

                float t = scene[i].bezierT;
                glm::vec3 p0 = scene[i].bezierPoints[0];
                glm::vec3 p1 = scene[i].bezierPoints[1];
                glm::vec3 p2 = scene[i].bezierPoints[2];
                glm::vec3 p3 = scene[i].bezierPoints[3];

                scene[i].position = (1.0f - t) * (1.0f - t) * (1.0f - t) * p0 +
                                    3.0f * (1.0f - t) * (1.0f - t) * t * p1 +
                                    3.0f * (1.0f - t) * t * t * p2 +
                                    t * t * t * p3;
            }

            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, scene[i].position);
            model = glm::rotate(model, glm::radians(scene[i].rotation.x), glm::vec3(1, 0, 0));
            model = glm::rotate(model, glm::radians(scene[i].rotation.y), glm::vec3(0, 1, 0));
            model = glm::rotate(model, glm::radians(scene[i].rotation.z), glm::vec3(0, 0, 1));
            model = glm::scale(model, scene[i].scale);
            
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

            for (size_t j = 0; j < scene[i].model.meshes.size(); ++j) {
                Mesh &currentMesh = scene[i].model.meshes[j];

                if ((int)i == selectedIndex) {
                    glUniform3f(kaLoc, 0.2f, 0.2f, 0.1f);
                    glUniform3f(kdLoc, 0.9f, 0.7f, 0.0f);
                    glUniform3f(ksLoc, 1.0f, 1.0f, 1.0f);
                    glUniform1f(qLoc, 64.0f);
                    
                    glUniform1i(hasTexLoc, false); 
                } else {
                    glUniform3fv(kaLoc, 1, &currentMesh.material.ka.x);
                    glUniform3fv(kdLoc, 1, &currentMesh.material.kd.x);
                    glUniform3fv(ksLoc, 1, &currentMesh.material.ks.x);
                    glUniform1f(qLoc, currentMesh.material.q);

                    if (currentMesh.material.textureID != 0) {
                        glUniform1i(hasTexLoc, true); 
                        glActiveTexture(GL_TEXTURE0);
                        glBindTexture(GL_TEXTURE_2D, currentMesh.material.textureID);
                        int texLoc = glGetUniformLocation(shaderProgram, "texture_diffuse1");
                        glUniform1i(texLoc, 0);
                    } else {
                        glUniform1i(hasTexLoc, false); 
                    }
                }

                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                currentMesh.draw();

                if (showWireframe) {
                    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    glEnable(GL_POLYGON_OFFSET_LINE);
                    glPolygonOffset(-1.0f, -1.0f);

                    glUniform1i(hasTexLoc, false); 

                    glUniform3f(kaLoc, 1.0f, 1.0f, 1.0f);
                    glUniform3f(kdLoc, 0.0f, 0.0f, 0.0f);
                    glUniform3f(ksLoc, 0.0f, 0.0f, 0.0f);

                    glUniform1i(glGetUniformLocation(shaderProgram, "texture_diffuse1"), 0);
                    currentMesh.draw();

                    glDisable(GL_POLYGON_OFFSET_LINE);
                    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); 
                }
            }
        }

        glfwSwapBuffers(window); 
        glfwPollEvents();
    }
    glfwTerminate(); 
    return 0;
}