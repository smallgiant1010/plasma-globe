#include "cone.hpp"
#include <cmath>
#include <glad/glad.h>
#include <utility>

Cone::Cone(std::unique_ptr<ConeData> coneData,
           std::shared_ptr<AnimationData> animationData, unsigned int VAO) {
  this->coneData = std::move(coneData);
  this->animationData = animationData;
  this->VAO = VAO;
  PI = std::acos(-1.0f);
  setupVectors();
  setupObjects();
}

Cone::~Cone() { cleanup(); }

Cone::Cone(const Cone &other) {
  this->coneData = std::make_unique<ConeData>(*other.coneData);
  this->animationData = other.animationData;
  this->VAO = other.VAO;
  this->PI = other.PI;
  setupVectors();
  setupObjects();
}

Cone &Cone::operator=(const Cone &other) {
  if (this != &other) {
    cleanup();
    this->coneData = std::make_unique<ConeData>(*other.coneData);
    this->animationData = other.animationData;
    this->VAO = other.VAO;
    this->PI = other.PI;

    position.clear();
    indices.clear();

    setupVectors();
    setupObjects();
  }
  return *this;
}

void Cone::draw(float time) {
  recomputeVectors(time);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glBufferSubData(GL_ARRAY_BUFFER, 0, position.size() * sizeof(float),
                  position.data());
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glDrawElements(GL_TRIANGLE_STRIP, indices.size(), GL_UNSIGNED_INT, (void *)0);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Cone::cleanup() {
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
}

void Cone::setupVectors() {
  glm::vec3 dir = glm::normalize(coneData->direction);
  glm::vec3 ref = (std::abs(dir.y) < 0.999f) ? glm::vec3(0.0f, 1.0f, 0.0f)
                                             : glm::vec3(1.0f, 0.0f, 0.0f);
  glm::vec3 u = glm::normalize(glm::cross(ref, dir));
  glm::vec3 v = glm::normalize(glm::cross(dir, u));
  for (unsigned int stackStep{}; stackStep <= stackCount; ++stackStep) {
    float t = static_cast<float>(stackStep) / stackCount;
    float z = coneData->depth * t;
    float r = coneData->contactRadius * t;
    for (unsigned int sectorStep{}; sectorStep <= sectorCount; ++sectorStep) {
      float theta = 2 * PI * sectorStep / sectorCount;
      float x = r * std::cos(theta);
      float y = r * std::sin(theta);
      glm::vec3 point = coneData->endpoint + dir * z + u * x + v * y;

      position.push_back(point.x);
      position.push_back(point.y);
      position.push_back(point.z);
    }
  }

  int k1, k2;
  for (unsigned int i{}; i < stackCount; ++i) {
    k1 = i * (sectorCount + 1);
    k2 = k1 + sectorCount + 1;
    for (unsigned int j{}; j < sectorCount; ++j, ++k1, ++k2) {
      if (i != 0) {
        indices.push_back(k1);
        indices.push_back(k1 + 1);
        indices.push_back(k2);
      }

      indices.push_back(k1 + 1);
      indices.push_back(k2 + 1);
      indices.push_back(k2);
    }
  }
}

void Cone::setupObjects() {
  glGenBuffers(1, &VBO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, position.size() * sizeof(float),
               position.data(), GL_DYNAMIC_DRAW);

  glGenBuffers(1, &EBO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
               indices.data(), GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Cone::recomputeVectors(float time) {
  // are we drawing inwards or outwards
  float alignment = glm::dot(glm::normalize(coneData->endpoint),
                             glm::normalize(coneData->direction)) >= 0.0f
                        ? 1.0f
                        : -1.0f;
  // calculate perturbation
  glm::vec3 baseDir = alignment * glm::normalize(coneData->direction);
  glm::vec3 reference = std::abs(baseDir.y) > 0.999f
                            ? glm::vec3(1.0f, 0.0f, 0.0f)
                            : glm::vec3(0.0f, 1.0f, 0.0f);
  glm::vec3 U = glm::normalize(glm::cross(reference, baseDir));
  glm::vec3 V = glm::normalize(glm::cross(baseDir, U));
  glm::vec3 waveU =
      U * animationData->amplitudeU *
      std::sin(animationData->frequencyU * time + animationData->phaseU);
  glm::vec3 waveV =
      V * animationData->amplitudeV *
      std::sin(animationData->frequencyV * time + animationData->phaseV);
  glm::vec3 newDir = alignment * glm::normalize(baseDir + waveU + waveV);

  // find new tip of cone
  glm::vec3 surface = coneData->sphereRadius * alignment * newDir;
  glm::vec3 endpoint = surface - newDir * coneData->depth;

  // recompute basis
  U = glm::normalize(glm::cross(reference, newDir));
  V = glm::normalize(glm::cross(newDir, U));

  // calculate new points
  for (unsigned int stackStep{}, i{}; stackStep <= stackCount; ++stackStep) {
    float t = static_cast<float>(stackStep) / stackCount;
    float z = coneData->depth * t;
    float r = coneData->contactRadius * t;
    for (unsigned int sectorStep{}; sectorStep <= sectorCount; ++sectorStep) {
      float theta = 2 * PI * sectorStep / sectorCount;
      float x = r * std::cos(theta);
      float y = r * std::sin(theta);
      glm::vec3 point = endpoint + newDir * z + U * x + V * y;

      position[i++] = point.x;
      position[i++] = point.y;
      position[i++] = point.z;
    }
  }
}
