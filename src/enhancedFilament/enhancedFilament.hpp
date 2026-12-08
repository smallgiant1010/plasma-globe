#pragma once
#include "abstract/primitive.hpp"
#include <glm/glm.hpp>


class EnhancedFilament : public Primitive {
public:
  EnhancedFilament(glm::vec3 p0, glm::vec3 p3, unsigned int VAO);
  ~EnhancedFilament() override;
  EnhancedFilament(const EnhancedFilament &other) = delete;
  EnhancedFilament &operator=(const EnhancedFilament &other) = delete;
  void draw(float) override;

private:
  unsigned int VAO;
  glm::vec3 p0;
  glm::vec3 p3;
  void cleanup();
  void setupVectors() override;
  void setupObjects() override;
};
