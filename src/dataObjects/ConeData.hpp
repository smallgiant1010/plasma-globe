#pragma once
#include <glm/glm.hpp>

struct ConeData {
  glm::vec3 endpoint;
  glm::vec3 direction;
  float contactRadius;
  float depth;
  float sphereRadius;
};
