#define GLFW_INCLUDE_NONE
#include "filamentSystem.hpp"
#include "dataObjects/BezierData.hpp"
#include "dataObjects/ConeData.hpp"
#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <cmath>

FilamentSystem::FilamentSystem(SystemConfiguration *sysConfig,
                               float innerRadius, float outerRadius,
                               unsigned int segments) {
  this->sysConfig = sysConfig;
  this->innerRadius = innerRadius;
  this->outerRadius = outerRadius;
  this->segments = segments;
  setupObjects();
  for (unsigned int i{}; i < sysConfig->filamentCount; ++i) {
    createDetailedFilament(innerRadius, outerRadius);
  }
}

FilamentSystem::~FilamentSystem() { cleanup(); }

FilamentSystem::FilamentSystem(const FilamentSystem &other) {
  this->sysConfig = other.sysConfig;
  this->innerRadius = other.innerRadius;
  this->outerRadius = other.outerRadius;
  this->generator = other.generator;
  setupObjects();
  for (auto &detailedFilament : other.detailedFilaments) {
    Filament *filament = detailedFilament.first.get();
    auto &cones = detailedFilament.second;
    std::unique_ptr<Filament> newFilament = std::make_unique<Filament>(
        basis, std::make_unique<BezierData>(*filament->getBezierData()),
        filament->getAnimationData(), filamentVAO);
    std::unique_ptr<Cone> inner = std::make_unique<Cone>(
        std::make_unique<ConeData>(*cones.first->getConeData()),
        cones.first->getAnimationData(), coneVAO);
    std::unique_ptr<Cone> outer = std::make_unique<Cone>(
        std::make_unique<ConeData>(*cones.second->getConeData()),
        cones.second->getAnimationData(), coneVAO);
    this->detailedFilaments.emplace(
        std::move(newFilament),
        std::make_pair(std::move(inner), std::move(outer)));
  }
}

FilamentSystem &FilamentSystem::operator=(const FilamentSystem &other) {
  if (this != &other) {
    basis.clear();
    detailedFilaments.clear();
    cleanup();
    this->sysConfig = other.sysConfig;
    this->innerRadius = other.innerRadius;
    this->outerRadius = other.outerRadius;
    this->generator = other.generator;
    setupObjects();
    for (auto &detailedFilament : other.detailedFilaments) {
      Filament *filament = detailedFilament.first.get();
      auto &cones = detailedFilament.second;
      std::unique_ptr<Filament> newFilament = std::make_unique<Filament>(
          basis, std::make_unique<BezierData>(*filament->getBezierData()),
          filament->getAnimationData(), filamentVAO);
      std::unique_ptr<Cone> inner = std::make_unique<Cone>(
          std::make_unique<ConeData>(*cones.first->getConeData()),
          cones.first->getAnimationData(), coneVAO);
      std::unique_ptr<Cone> outer = std::make_unique<Cone>(
          std::make_unique<ConeData>(*cones.second->getConeData()),
          cones.second->getAnimationData(), coneVAO);
      this->detailedFilaments.emplace(
          std::move(newFilament),
          std::make_pair(std::move(inner), std::move(outer)));
    }
  }

  return *this;
}

void FilamentSystem::drawFilaments(float time) const {
  glBindVertexArray(filamentVAO);
  for (auto &detailedFilament : detailedFilaments) {
    detailedFilament.first->draw(time);
  }

  glBindVertexArray(0);
}

void FilamentSystem::drawEnhancedFilaments(float time) const {
  glBindVertexArray(enhancedFilamentVAO);
  for (auto &enhancedFilament : enhancedFilaments) {
    enhancedFilament.first->draw(time);
  }

  glBindVertexArray(0);
}

void FilamentSystem::drawContactSpots(float time,
                                      bool drawEnhancedCones) const {
  glBindVertexArray(coneVAO);
  for (auto &detailedFilament : detailedFilaments) {
    detailedFilament.second.first->draw(time);
    detailedFilament.second.second->draw(time);
  }

  if (drawEnhancedCones) {
    for (auto &enhancedFilament : enhancedFilaments) {
      enhancedFilament.second.first->draw(time);
      enhancedFilament.second.second->draw(time);
    }
  }

  glBindVertexArray(0);
}

bool FilamentSystem::checkFilamentCount() {
  if (sysConfig->filamentCount != detailedFilaments.size()) {
    while (sysConfig->filamentCount < detailedFilaments.size()) {
      destroyDetailedFilament();
    }
    while (sysConfig->filamentCount > detailedFilaments.size()) {
      createDetailedFilament(innerRadius, outerRadius);
    }
    return true;
  }
  if (sysConfig->enhancedFilamentCount != enhancedFilaments.size()) {
    while (sysConfig->enhancedFilamentCount < enhancedFilaments.size()) {
      destroyEnhancedFilament();
    }
    while (sysConfig->enhancedFilamentCount > enhancedFilaments.size()) {
      createEnhancedFilament(innerRadius, outerRadius);
    }
    return true;
  }
  return false;
}

void FilamentSystem::createEnhancedFilament(float innerRadius,
                                            float outerRadius) {
  std::pair<glm::vec3, glm::vec3> points =
      randomSpherePoints(innerRadius, outerRadius);
  std::unique_ptr<EnhancedFilament> newEnhancedFilament =
      std::make_unique<EnhancedFilament>(points.first, points.second,
                                         enhancedFilamentVAO);
  std::shared_ptr<AnimationData> animationData =
      std::make_shared<AnimationData>(AnimationData{
          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, innerRadius, outerRadius});
  std::unique_ptr<Cone> inner =
      addContactSpot(points.first, -glm::normalize(points.first), innerRadius,
                     sysConfig->innerContactRadius * 1.5f, animationData);
  std::unique_ptr<Cone> outer =
      addContactSpot(points.second, glm::normalize(points.second), outerRadius,
                     sysConfig->outerContactRadius * 1.5f, animationData);
  enhancedFilaments.emplace(std::move(newEnhancedFilament),
                            std::make_pair(std::move(inner), std::move(outer)));
}

void FilamentSystem::createDetailedFilament(float innerRadius,
                                            float outerRadius) {
  float amplitudeU =
      randomFloat(sysConfig->minAmplitude, sysConfig->maxAmplitude);
  float amplitudeV =
      randomFloat(sysConfig->minAmplitude, sysConfig->maxAmplitude);
  float frequencyU =
      randomFloat(sysConfig->minFrequency, sysConfig->maxFrequency);
  float frequencyV =
      randomFloat(sysConfig->minFrequency, sysConfig->maxFrequency);
  float phaseU = randomFloat(sysConfig->minPhase, sysConfig->maxPhase);
  float phaseV = randomFloat(sysConfig->minPhase, sysConfig->maxPhase);
  std::shared_ptr<AnimationData> animationData =
      std::make_shared<AnimationData>(
          AnimationData{amplitudeU, amplitudeV, frequencyU, frequencyV, phaseU,
                        phaseV, innerRadius, outerRadius});
  std::pair<glm::vec3, glm::vec3> points =
      randomSpherePoints(innerRadius, outerRadius);
  std::unique_ptr<Filament> newFilament =
      addFilament(points.first, points.second, animationData);
  std::unique_ptr<Cone> inner =
      addContactSpot(points.first, -glm::normalize(points.first), innerRadius,
                     sysConfig->innerContactRadius, animationData);
  std::unique_ptr<Cone> outer =
      addContactSpot(points.second, glm::normalize(points.second), outerRadius,
                     sysConfig->outerContactRadius, animationData);
  detailedFilaments.emplace(std::move(newFilament),
                            std::make_pair(std::move(inner), std::move(outer)));
}

void FilamentSystem::destroyEnhancedFilament() {
  if (enhancedFilaments.empty())
    return;
  enhancedFilaments.erase(enhancedFilaments.begin());
}

void FilamentSystem::destroyDetailedFilament() {
  if (detailedFilaments.empty())
    return;
  detailedFilaments.erase(detailedFilaments.begin());
}

void FilamentSystem::cleanup() {
  glDeleteVertexArrays(1, &filamentVAO);
  glDeleteVertexArrays(1, &coneVAO);
}

std::unique_ptr<Filament>
FilamentSystem::addFilament(glm::vec3 p0, glm::vec3 p3,
                            std::shared_ptr<AnimationData> animationData) {
  // imaginary cylinder axis
  glm::vec3 axis = glm::normalize(p3 - p0);
  glm::vec3 reference = std::abs(axis.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f)
                                                : glm::vec3(1.0f, 0.0f, 0.0f);

  // linear interpolation
  float t1 = randomFloat(0.2f, 0.45f);
  float t2 = randomFloat(0.5f, 0.75f);

  // random rotation around axis
  float offset1 = randomFloat(0.05f, 0.25f);
  float offset2 = randomFloat(0.05f, 0.25f);
  float angle1 = randomFloat(0.0f, 360.0f);
  float angle2 = randomFloat(0.0f, 360.0f);

  // initial points on axis
  glm::vec3 p1 = (1 - t1) * p0 + t1 * p3;
  glm::vec3 p2 = (1 - t2) * p0 + t2 * p3;

  // perpendicular vectors to axis
  glm::vec3 U = glm::normalize(glm::cross(axis, reference));
  glm::vec3 V = glm::normalize(glm::cross(axis, U));

  // points moved away from axis
  p1 += offset1 * (std::cos(glm::radians(angle1)) * U +
                   std::sin(glm::radians(angle1)) * V);
  p2 += offset2 * (std::cos(glm::radians(angle2)) * U +
                   std::sin(glm::radians(angle2)) * V);

  // ensure no point draws out of outer sphere
  if (glm::length(p1) > glm::length(p3)) {
    p1 = glm::normalize(p1) * (glm::length(p3) - 0.01f);
  }
  if (glm::length(p2) > glm::length(p3)) {
    p2 = glm::normalize(p2) * (glm::length(p3) - 0.01f);
  }

  return std::make_unique<Filament>(
      basis, std::make_unique<BezierData>(BezierData{p0, p1, p2, p3, segments}),
      animationData, filamentVAO);
}

std::unique_ptr<Cone>
FilamentSystem::addContactSpot(glm::vec3 p, glm::vec3 d, float sphereRadius,
                               float contactRadius,
                               std::shared_ptr<AnimationData> animationData) {
  return std::make_unique<Cone>(
      std::make_unique<ConeData>(
          ConeData{p, d, contactRadius, sysConfig->depth, sphereRadius}),
      animationData, coneVAO);
}

std::pair<glm::vec3, glm::vec3>
FilamentSystem::randomSpherePoints(float innerRadius, float outerRadius) {
  // generate random points on sphere
  const float PI = std::acos(-1.0f);
  float u = randomFloat(-1.0f, 1.0f);
  float phi = randomFloat(0.0f, 2.0f * PI);
  float xy = std::sqrt(1.0f - u * u);
  glm::vec3 p0 = glm::vec3(innerRadius * xy * std::cos(phi),
                           innerRadius * xy * std::sin(phi), innerRadius * u);
  glm::vec3 p3 = p0 * (outerRadius / innerRadius);

  // make the points a little inwards so the cones have space to render
  p0 = glm::normalize(p0) * (innerRadius + sysConfig->depth);
  p3 = glm::normalize(p3) * (outerRadius - sysConfig->depth);

  return {p0, p3};
}

void FilamentSystem::setupObjects() {
  glGenVertexArrays(1, &filamentVAO);
  glBindVertexArray(filamentVAO);
  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);
  glEnableVertexAttribArray(2);
  glGenVertexArrays(1, &coneVAO);
  glBindVertexArray(coneVAO);
  glEnableVertexAttribArray(0);
  glGenVertexArrays(1, &enhancedFilamentVAO);
  glBindVertexArray(enhancedFilamentVAO);
  glEnableVertexAttribArray(0);
  glBindVertexArray(0);
  std::function<float(float)> firstFunction = [](const float t) -> float {
    return std::pow(1 - t, 3);
  };
  basis.push_back(firstFunction);

  std::function<float(float)> secondFunction = [](const float t) -> float {
    return 3 * std::pow(1 - t, 2) * t;
  };
  basis.push_back(secondFunction);

  std::function<float(float)> thirdFunction = [](const float t) -> float {
    return 3 * (1 - t) * t * t;
  };
  basis.push_back(thirdFunction);

  std::function<float(float)> fourthFunction = [](const float t) -> float {
    return std::pow(t, 3);
  };
  basis.push_back(fourthFunction);

  std::function<float(float)> firstDerivativeFunction =
      [](const float t) -> float { return 3 * std::pow(1 - t, 2); };
  basis.push_back(firstDerivativeFunction);

  std::function<float(float)> secondDerivativeFunction =
      [](const float t) -> float { return 6 * (1 - t) * t; };
  basis.push_back(secondDerivativeFunction);

  std::function<float(float)> thirdDerivativeFunction =
      [](const float t) -> float { return 3 * t * t; };
  basis.push_back(thirdDerivativeFunction);
}

float FilamentSystem::randomFloat(float min, float max) {
  std::uniform_real_distribution<float> dist(min, max);
  return dist(generator);
}
