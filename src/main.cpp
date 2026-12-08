#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/constants.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <iostream>
#include <utility>

#include "benchmark/benchmark.hpp"
#include "blur/blur.hpp"
#include "camera/camera.hpp"
#include "dataObjects/SystemConfiguration.hpp"
#include "filamentSystem/filamentSystem.hpp"
#include "hdr/hdr.hpp"
#include "quad/quad.hpp"
#include "shader/shader.hpp"
#include "sphere/sphere.hpp"

// macros/constants
#define MAX_WIDTH 1000
#define MAX_HEIGHT 600
#define MAX_FILAMENTS 300
#define MIN_FILAMENTS 1
#define MIN_THICKNESS 0.005
#define MAX_THICKNESS 0.025
#define MIN_FINGERS 0
#define MAX_FINGERS 10
#define TABLE_SIZE 256
const float TWO_PI = 2.0f * std::acos(-1.0f);

// paths
std::string innerSphereVertexShader =
    "assets/inner_sphere_glsl/sphere.vert.glsl";
std::string innerSphereFragmentShader =
    "assets/inner_sphere_glsl/sphere.frag.glsl";
std::string outerSphereVertexShader =
    "assets/outer_sphere_glsl/sphere.vert.glsl";
std::string outerSphereFragmentShader =
    "assets/outer_sphere_glsl/sphere.frag.glsl";
std::string filamentVertexShader = "assets/filament_glsl/filament.vert.glsl";
std::string filamentFragmentShader = "assets/filament_glsl/filament.frag.glsl";
std::string hdrVertexShader = "assets/hdr_glsl/hdr.vert.glsl";
std::string hdrFragmentShader = "assets/hdr_glsl/hdr.frag.glsl";
std::string blurVertexShader = "assets/blur_glsl/blur.vert.glsl";
std::string blurFragmentShader = "assets/blur_glsl/blur.frag.glsl";
std::string coneVertexShader = "assets/cone_glsl/cone.vert.glsl";
std::string coneFragmentShader = "assets/cone_glsl/cone.frag.glsl";
std::string enhancedFilamentVertexShader =
    "assets/enhanced_filament_glsl/enhanced_filament.vert.glsl";
std::string enhancedFilamentFragmentShader =
    "assets/enhanced_filament_glsl/enhanced_filament.frag.glsl";
std::string enhancedFilamentGeometryShader =
    "assets/enhanced_filament_glsl/enhanced_filament.geom.glsl";

// configurable properties
glm::vec3 glassColor(0.61f, 0.66f, 0.71f);
glm::vec3 lightDirection(-1.0f, -1.0f, -1.0f);
glm::vec3 innerSphereColor(0.0f);
glm::vec3 baseReflectivity(0.04f);
constexpr float shininess = 64.0f;
const float PI = std::acos(-1.0f);
constexpr float filamentEmissionIntensity = 5.0f;
constexpr float contactEmissionIntensity = 4.0f;
constexpr float enhancedFilamentEmissionIntensity = 10.0f;
constexpr float filamentBloomStrength = 5.0f;
constexpr float contactBloomStrength = 3.0f;
constexpr float enhancedFilamentBloomStrength = 10.0f;
constexpr float weights[5] = {0.227027f, 0.1945946f, 0.1216216f, 0.054054f,
                              0.016216f};
glm::vec3 pink(0.85, 0.02, 0.20);
constexpr float enhancedAmplitude = 0.1f;
constexpr float enhancedFrequency = 1.5f;
constexpr float enhancedPhase = 0.0f;
constexpr float enhancedSpatialScale = 2.0f;
constexpr float enhancedTemporalScale = 15.0f;
struct SystemConfiguration sysConfig{
    200,    // filamentCount
    0.005f, // filamentThickness
    0.02f,  // inner contact Radius
    0.05f,  // outer contact Radius
    0.03f,  // depth
    1.0f,   // maxAmp
    0.8f,   // minAmp
    1.8f,   // maxFreq
    1.5f,   // minFreq
    0.0f,   // maxPhase
    TWO_PI, // minPhase
    0.01f,  // enhanced Filament thickness
    0       // enhanced Filament Count
};
static constexpr int mode = 2; // 0 for wave, 1 for value, 2 for perlin

// global states
float lastX = 400.0f;
float lastY = 300.0f;
bool firstMouseMovement = true;
bool isLocked = false;
bool wasPressed = false;
float deltaTime{};
float lastFrame{};
float lastFilamentUpdateTime{};
bool drawEnhancedFilaments = false;

// global objects
Camera camera(45.0f, (float)MAX_WIDTH / (float)MAX_HEIGHT, 0.1f, 100.0f);
Benchmark *benchmark;
HDRBuffer *hdrBuffer;
Blur *blur;
unsigned int bindingPoint{};
unsigned int UBO;
glm::vec4 gradients[TABLE_SIZE]{};
glm::ivec4 permutationTable[TABLE_SIZE / 2]{};

// glfw related
void processInput(GLFWwindow *window);
void framebuffer_size_callback(GLFWwindow *, int width, int height);
void mouse_callback(GLFWwindow *window, double xpos, double ypos);
void scroll_callback(GLFWwindow *, double, double yOffset);

// helper functions
void renderObject(Shader *shader, Primitive *primitive, float time);
void renderFilaments(Shader *shader, FilamentSystem *filamentSystem,
                     float time);
void renderContactSpots(Shader *shader, FilamentSystem *filamentSystem,
                        float time);
void renderBlur(Shader *blurShader, Quad *screenQuad, bool &horizontal,
                bool &first);
void renderEnhancedFilaments(Shader *shader, FilamentSystem *filamentSystem,
                             float time);
void setupShaderMatrices(Shader *shader);
void drawImgui();
void setupUBO();
void bindUBO(Shader *shader);

int main(void) {
  glfwInit();
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
  glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
  // allowing 4x MSAA
  glfwWindowHint(GLFW_SAMPLES, 4);

  GLFWwindow *window =
      glfwCreateWindow(MAX_WIDTH, MAX_HEIGHT, "Plasma Globe", NULL, NULL);
  if (window == NULL) {
    std::cout << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return EXIT_FAILURE;
  }
  glfwMakeContextCurrent(window);
  glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
  glfwSetCursorPosCallback(window, mouse_callback);
  glfwSetScrollCallback(window, scroll_callback);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cout << "Failed to initialize GLAD" << std::endl;
    return EXIT_FAILURE;
  }

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  ImGui_ImplOpenGL3_Init();

  {
    // Enable MSAA
    glEnable(GL_MULTISAMPLE);

    // Manipulating depth and blend
    glEnable(GL_DEPTH_TEST);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    benchmark = new Benchmark(0.5f);
    hdrBuffer = new HDRBuffer(0.5f, MAX_WIDTH, MAX_HEIGHT);
    blur = new Blur(3, MAX_WIDTH, MAX_HEIGHT);

    Shader outerSphereShader(outerSphereVertexShader,
                             outerSphereFragmentShader);
    outerSphereShader.use();
    outerSphereShader.setVec3("material.ambient", glassColor);
    outerSphereShader.setVec3("material.diffuse", glassColor);
    outerSphereShader.setVec3("material.specular", glm::vec3(1.0f));
    outerSphereShader.setFloat("material.shininess", shininess);
    outerSphereShader.setVec3("light.ambient", glm::vec3(0.03f));
    outerSphereShader.setVec3("light.diffuse", glm::vec3(0.8f));
    outerSphereShader.setVec3("light.specular", glm::vec3(1.0f));
    outerSphereShader.setVec3("light.direction", lightDirection);
    outerSphereShader.setVec3("F0", baseReflectivity);

    Shader innerSphereShader(innerSphereVertexShader,
                             innerSphereFragmentShader);
    innerSphereShader.use();
    innerSphereShader.setVec3("objectColor", innerSphereColor);

    Shader filamentShader(filamentVertexShader, filamentFragmentShader);
    filamentShader.use();
    filamentShader.setFloat("emissionIntensity", filamentEmissionIntensity);
    filamentShader.setFloat("bloomStrength", filamentBloomStrength);
    filamentShader.setVec3("pink", pink);
    filamentShader.setFloat("PI", PI);

    Shader coneShader(coneVertexShader, coneFragmentShader);
    coneShader.use();
    coneShader.setVec3("pink", pink);
    coneShader.setFloat("emissionIntensity", contactEmissionIntensity);
    coneShader.setFloat("bloomStrength", contactBloomStrength);

    Shader blurShader(blurVertexShader, blurFragmentShader);
    blurShader.use();
    blurShader.setInt("image", 0);
    for (unsigned int i{}; i < (sizeof(weights) / sizeof(float)); ++i) {
      blurShader.setFloat("weight[" + std::to_string(i) + "]",
                          i[weights]); // feeling quirky
    }

    Shader hdrShader(hdrVertexShader, hdrFragmentShader);
    hdrShader.use();
    hdrShader.setInt("hdrBuffer", 0);
    hdrShader.setInt("bloomBlur", 1);
    hdrShader.setFloat("exposure", hdrBuffer->getExposure());

    Shader enhancedFilamentShader(enhancedFilamentVertexShader,
                                  enhancedFilamentFragmentShader,
                                  enhancedFilamentGeometryShader);
    enhancedFilamentShader.use();
    enhancedFilamentShader.setVec3("pink", pink);
    enhancedFilamentShader.setFloat("emissionIntensity",
                                    enhancedFilamentEmissionIntensity);
    enhancedFilamentShader.setFloat("bloomStrength",
                                    enhancedFilamentBloomStrength);
    enhancedFilamentShader.setFloat("PI", PI);
    enhancedFilamentShader.setFloat("amplitude", enhancedAmplitude);
    enhancedFilamentShader.setFloat("frequency", enhancedFrequency);
    enhancedFilamentShader.setFloat("phase", enhancedPhase);
    enhancedFilamentShader.setFloat("spatialScale", enhancedSpatialScale);
    enhancedFilamentShader.setFloat("temporalScale", enhancedTemporalScale);
    enhancedFilamentShader.setFloat("width", sysConfig.enhancedFilamentWidth);
    enhancedFilamentShader.setInt("mode", mode);
    setupUBO();
    bindUBO(&enhancedFilamentShader);

    Sphere outerGlass("outer", 1.0f, 48, 24);
    Sphere innerElectrode("inner", 0.2f, 48, 24);
    Quad screenQuad;

    benchmark->startCPUClock();
    FilamentSystem filamentSystem(&sysConfig, innerElectrode.getRadius(),
                                  outerGlass.getRadius());
    lastFilamentUpdateTime = benchmark->endCPUClock();

    while (!glfwWindowShouldClose(window)) {
      float currentFrame = glfwGetTime();
      deltaTime = currentFrame - lastFrame;
      lastFrame = currentFrame;

      benchmark->calculateDrawTime(currentFrame);
      processInput(window);

      benchmark->startCPUClock();
      bool modification = filamentSystem.checkFilamentCount();
      float time = benchmark->endCPUClock();
      if (modification) {
        lastFilamentUpdateTime = time;
      }

      // first pass to fill the frame buffer
      hdrBuffer->bindFBO();
      renderObject(&innerSphereShader, &innerElectrode, 0.0f);

      benchmark->startCPUClock();
      benchmark->startGPUClock();
      renderFilaments(&filamentShader, &filamentSystem, currentFrame);
      renderContactSpots(&coneShader, &filamentSystem, currentFrame);
      renderEnhancedFilaments(&enhancedFilamentShader, &filamentSystem,
                              currentFrame);
      benchmark->endCPUClock();
      benchmark->endGPUClock();

      renderObject(&outerSphereShader, &outerGlass, 0.0f);
      hdrBuffer->unbindFBO();
      glDisable(GL_DEPTH_TEST);
      glDisable(GL_BLEND);

      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, hdrBuffer->getCBO()[1]);

      hdrShader.use();
      hdrShader.setInt("hdrBuffer", 0);

      // second pass to set blur
      bool horizontal = true, first = true;
      renderBlur(&blurShader, &screenQuad, horizontal, first);

      // third pass to render the scene with hdr and bloom
      hdrBuffer->bindCBO(blur->getCBO()[!horizontal]);
      renderObject(&hdrShader, &screenQuad, 0.0f);

      drawImgui();
      glfwSwapBuffers(window);
      glfwPollEvents();
    }
  }
  delete benchmark;
  delete hdrBuffer;
  delete blur;
  glDeleteBuffers(1, &UBO);

  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwDestroyWindow(window);
  glfwTerminate();
  return EXIT_SUCCESS;
}

void processInput(GLFWwindow *window) {
  if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    glfwSetWindowShouldClose(window, true);
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    camera.ProcessKeyboard(DIRECTION::FORWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    camera.ProcessKeyboard(DIRECTION::BACKWARD, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    camera.ProcessKeyboard(DIRECTION::RIGHT, deltaTime);
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    camera.ProcessKeyboard(DIRECTION::LEFT, deltaTime);
  bool isPressed = glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS;
  if (isPressed && !wasPressed) {
    isLocked = !isLocked;
    glfwSetInputMode(window, GLFW_CURSOR,
                     isLocked ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    if (isLocked)
      firstMouseMovement = true;
  }
  wasPressed = isPressed;
  drawEnhancedFilaments = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
}

void framebuffer_size_callback(GLFWwindow *, int width, int height) {
  glViewport(0, 0, width, height);

  camera.setAspectRatio(static_cast<float>(width) / static_cast<float>(height));
  hdrBuffer->resize(width, height);
  blur->resize(width, height);
}

void mouse_callback(GLFWwindow *window, double xpos, double ypos) {
  if (glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED)
    return;

  if (firstMouseMovement) {
    lastX = xpos;
    lastY = ypos;
    firstMouseMovement = false;
  }

  float xOffset = xpos - lastX;
  float yOffset = ypos - lastY;
  lastX = xpos;
  lastY = ypos;

  camera.ProcessMouse(xOffset, yOffset);
}

void scroll_callback(GLFWwindow *, double, double yOffset) {
  camera.ProcessScroll(yOffset);
}

void renderObject(Shader *shader, Primitive *primitive, float time) {
  shader->use();
  Sphere *sphere = dynamic_cast<Sphere *>(primitive);
  if (sphere) {
    setupShaderMatrices(shader);
    if (sphere->getName() == "outer") {
      glEnable(GL_BLEND);
      glDepthMask(GL_FALSE);
      shader->setVec3("viewPos", camera.getPosition());
    }
  }
  primitive->draw(time);
}

void renderFilaments(Shader *shader, FilamentSystem *filamentSystem,
                     float time) {
  shader->use();
  setupShaderMatrices(shader);
  shader->setFloat("width", sysConfig.filamentThickness);
  filamentSystem->drawFilaments(time);
}

void renderContactSpots(Shader *shader, FilamentSystem *filamentSystem,
                        float time) {
  shader->use();
  glDisable(GL_CULL_FACE);
  setupShaderMatrices(shader);
  filamentSystem->drawContactSpots(time, drawEnhancedFilaments);
  glEnable(GL_CULL_FACE);
}

void renderBlur(Shader *blurShader, Quad *screenQuad, bool &horizontal,
                bool &first) {
  glDisable(GL_DEPTH_TEST);
  glDepthMask(GL_FALSE);
  glDisable(GL_BLEND);
  int oldViewport[4];
  glGetIntegerv(GL_VIEWPORT, oldViewport);
  glViewport(0, 0, blur->getWidth(), blur->getHeight());
  blurShader->use();
  for (int i{}; i < blur->getAmount(); ++i) {
    glBindFramebuffer(GL_FRAMEBUFFER, blur->getFBO()[horizontal]);
    blurShader->setInt("horizontal", horizontal);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,
                  first ? hdrBuffer->getCBO()[1] : blur->getCBO()[!horizontal]);
    renderObject(blurShader, screenQuad, 0.0f);
    horizontal = !horizontal;
    if (first)
      first = false;
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glViewport(oldViewport[0], oldViewport[1], oldViewport[2], oldViewport[3]);
  glEnable(GL_DEPTH_TEST);
  glDepthMask(GL_TRUE);
  glEnable(GL_BLEND);
}

void renderEnhancedFilaments(Shader *shader, FilamentSystem *filamentSystem,
                             float time) {
  if (drawEnhancedFilaments) {
    shader->use();
    setupShaderMatrices(shader);
    shader->setFloat("t", time);
    shader->setVec3("cameraPosition", camera.getPosition());
    filamentSystem->drawEnhancedFilaments(time);
  }
}

void setupShaderMatrices(Shader *shader) {
  glm::mat4 model(1.0f);
  shader->setMat4("model", model);
  shader->setMat4("view", camera.getViewMatrix());
  shader->setMat4("projection", camera.getProjectionMatrix());
}

void drawImgui() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();
  if (ImGui::Begin("Monitor")) {
    if (ImGui::BeginTabBar("Tabs")) {
      if (ImGui::BeginTabItem("Parameters")) {
        ImGui::SliderInt("Number Of Filaments",
                         reinterpret_cast<int *>(&sysConfig.filamentCount),
                         MIN_FILAMENTS, MAX_FILAMENTS);
        ImGui::SliderInt(
            "Number Of Fingers",
            reinterpret_cast<int *>(&sysConfig.enhancedFilamentCount),
            MIN_FINGERS, MAX_FINGERS);
        ImGui::SliderFloat("Filament Thickness", &sysConfig.filamentThickness,
                           MIN_THICKNESS, MAX_THICKNESS);
        ImGui::EndTabItem();
      }
      if (ImGui::BeginTabItem("Performance")) {
        ImGui::Text("FPS: %.0f", ImGui::GetIO().Framerate);
        ImGui::Text("Frame Time: %.3f ms", 1000.0f / ImGui::GetIO().Framerate);
        ImGui::Text("Filament Generation Time: %.3f ms",
                    lastFilamentUpdateTime);
        ImGui::Text("CPU Draw Submission Time: %.3f ms",
                    benchmark->getCPUDrawTime());
        ImGui::Text("GPU Draw Time: %.3f ms", benchmark->getGPUDrawTime());
        ImGui::EndTabItem();
      }
      ImGui::EndTabBar();
    }
  }

  ImGui::End();
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void setupUBO() {
  glGenBuffers(1, &UBO);
  glBindBuffer(GL_UNIFORM_BUFFER, UBO);
  glBufferData(GL_UNIFORM_BUFFER, sizeof(gradients) + sizeof(permutationTable),
               NULL, GL_STATIC_DRAW);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);

  auto PRN = [](float x) -> float {
    return glm::fract(std::sin(x) * 43758.5453123f);
  };

  auto getPermutation = [&](int idx) -> int & {
    int group = idx / 4;
    int component = idx % 4;
    return permutationTable[group][component];
  };

  // Generate random unit gradients
  for (int i = 0; i < TABLE_SIZE; ++i) {
    float angle = PRN(static_cast<float>(i)) * 2.0f * glm::pi<float>();
    gradients[i] = glm::vec4(std::cos(angle), std::sin(angle), 0.0f, 0.0f);
    getPermutation(i) = i;
  }

  // Fisher-Yates shuffle
  for (int i = TABLE_SIZE - 1; i > 0; --i) {
    int randomIndex =
        static_cast<int>(PRN(static_cast<float>(i) + 200.0f) * (i + 1));
    std::swap(getPermutation(i), getPermutation(randomIndex));
  }

  // Duplicate permutation table
  for (int i = 0; i < TABLE_SIZE; ++i) {
    getPermutation(TABLE_SIZE + i) = getPermutation(i);
  }
}

void bindUBO(Shader *shader) {
  unsigned int index =
      glGetUniformBlockIndex(shader->shaderID, "PerlinNoiseData");
  glUniformBlockBinding(shader->shaderID, index, bindingPoint);
  glBindBufferBase(GL_UNIFORM_BUFFER, bindingPoint, UBO);
  glBindBuffer(GL_UNIFORM_BUFFER, UBO);
  glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(gradients), gradients);
  glBufferSubData(GL_UNIFORM_BUFFER, sizeof(gradients),
                  sizeof(permutationTable), permutationTable);
  glBindBuffer(GL_UNIFORM_BUFFER, 0);
}
