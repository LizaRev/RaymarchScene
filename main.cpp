#define GL_SILENCE_DEPRECATION
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

const unsigned int WIDTH = 800;
const unsigned int HEIGHT = 600;

glm::vec3 cameraPos = glm::vec3(0.0f,2.5f, 5.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.3f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f,0.0f);
float yaw = -90.0f,pitch = -15.0f,lastX = 400.0f,lastY = 300.0f;
float deltaTime = 0.0f, lastFrame = 0.0f;
bool firstMouse = true;

const char* fragmentShaderSource = R"(
#version 120
uniform vec3 camPos;
uniform vec3 camFront;
uniform vec3 camUp;
uniform float aspect;
vec3 lightDir = normalize(vec3(0.5, 0.8, 0.2)); 

float sdBox(vec3 p, vec3 b) {
    vec3 q = abs(p) - b;
    return length(max(q,0.0)) + min(max(q.x,max(q.y,q.z)),0.0);
}

float map (vec3 p) {
    float ground = p.y + 1.0;
    vec3 q = p - vec3(0.0, 0.1, -2.0); 
    float box = sdBox(q, vec3(1.0));   
    return min(ground, box);
}

// Покращена функція тіней (res - початкова яскравість тіні)
float shadow(vec3 ro, vec3 rd) {
    float res = 1.0;
    float t = 0.05;
    for(int i = 0; i < 40; i++) {
        float h = map(ro + rd * t);
        if(h < 0.001) return 0.4;
        res = min(res, 10.0 * h / t); 
        t += h;
        if(t > 8.0) break;
    }
    return clamp(res, 0.4, 1.0);
}

vec3 getNormal(vec3 p) {
    vec2 e = vec2(0.001, 0.0);
    return normalize(vec3(
        map(p+e.xyy) - map(p-e.xyy),
        map(p+e.yxy) - map(p-e.yxy),
        map(p+e.yyx) - map(p-e.yyx)
    ));
}

void main() {
    vec2 uv = (gl_FragCoord.xy / vec2(800.0, 600.0)) * 2.0 - 1.0;
    uv.x *= aspect;

    vec3 forward = normalize(camFront);
    vec3 right = normalize(cross(forward, camUp));
    vec3 up = cross(right, forward);
    vec3 rd = normalize(uv.x * right + uv.y * up + 1.5 * forward);

    float t = 0.0;
    int hit = 0;

    for(int i = 0; i < 120; i++) {
        vec3 p = camPos + rd * t;
        float d = map(p);
        if(d < 0.001) { hit = 1; break; }
        if(t > 50.0) break;
        t += d;
    }

    vec3 skyColor = vec3(0.5, 0.7, 1.0);
    vec3 color = skyColor;

    if(hit == 1) {
        vec3 p = camPos + rd * t;
        vec3 n = getNormal(p);
        
        float diff = max(dot(n, lightDir), 0.0);
        float sh = shadow(p + n * 0.05, lightDir);

        if(p.y < -0.98) { 
            vec3 refDir = reflect(rd, n);
            float rt = 0.0;
            int refHit = 0;

            for(int j = 0; j < 60; j++) {
                float rd_dist = map(p + n * 0.05 + refDir * rt);
                if(rd_dist < 0.001) { refHit = 1; break; }
                rt += rd_dist;
                if(rt > 15.0) break;
            }

            vec3 checkCol = (mod(floor(p.x) + floor(p.z), 2.0) > 0.5) ? vec3(0.2) : vec3(0.3);

            if(refHit == 1) {
                vec3 rp = p + refDir * rt;
                vec3 rn = getNormal(rp);
                float refDiff = max(dot(rn, lightDir), 0.0);
                float refSh = shadow(rp + rn * 0.05, lightDir); 
                vec3 refObjCol = (rp.y < -0.98) ? vec3(0.2) : vec3(1.0, 0.2, 0.2);
                vec3 finalRefCol = (refObjCol * 0.2) + refObjCol * refDiff * refSh;
                color = mix(checkCol, finalRefCol, 0.4); 
            } else {
                color = mix(checkCol, skyColor, 0.3); 
            }
            color *= sh; 

        } else {
            vec3 objCol = vec3(1.0, 0.2, 0.2);
            color = (objCol * 0.3) + objCol * diff * sh;
        }

        color = mix(color, skyColor, 1.0 - exp(-0.01 * t));
    }

    gl_FragColor = vec4(color, 1.0);
}
)";

void checkShader(GLuint shader) {
    GLint success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cout << "SHADER ERROR: " << infoLog << std::endl;
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = false; }
    yaw += (xpos - lastX) * 0.1f;
    pitch += (lastY - ypos) * 0.1f;
    lastX = xpos; lastY = ypos;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    cameraFront = glm::normalize(glm::vec3(
        cos(glm::radians(yaw))*cos(glm::radians(pitch)),
        sin(glm::radians(pitch)),
        sin(glm::radians(yaw))*cos(glm::radians(pitch))
    ));
}

void processInput(GLFWwindow *window) {
    float speed = 4.0f * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) cameraPos += speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) cameraPos -= speed * cameraFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
}

int main() {
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Ray Tracing Fixed", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentShaderSource, NULL);
    glCompileShader(fs);
    checkShader(fs);

    GLuint prog = glCreateProgram();
    glAttachShader(prog, fs);
    glLinkProgram(prog);

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        glUseProgram(prog);

        glUniform3fv(glGetUniformLocation(prog, "camPos"), 1, glm::value_ptr(cameraPos));
        glUniform3fv(glGetUniformLocation(prog, "camFront"), 1, glm::value_ptr(cameraFront));
        glUniform3fv(glGetUniformLocation(prog, "camUp"), 1, glm::value_ptr(cameraUp));
        glUniform1f(glGetUniformLocation(prog, "aspect"), (float)WIDTH/HEIGHT);

        glBegin(GL_QUADS);
            glVertex2f(-1, -1);
            glVertex2f(1, -1);
            glVertex2f(1, 1);
            glVertex2f(-1, 1);
        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}