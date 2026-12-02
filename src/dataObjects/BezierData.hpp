#pragma once
#include <glm/glm.hpp>

struct BezierData {
  glm::vec3 p0;
  glm::vec3 p1;
  glm::vec3 p2;
  glm::vec3 p3;
  unsigned int segments;
};
