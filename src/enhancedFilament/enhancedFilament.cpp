#include "enhancedFilament/enhancedFilament.hpp"
#include <glad/glad.h>

EnhancedFilament::EnhancedFilament(glm::vec3 p0, glm::vec3 p3,
                                   unsigned int VAO) {
  this->VAO = VAO;
  this->p0 = p0;
  this->p3 = p3;
  setupVectors();
  setupObjects();
}

EnhancedFilament::~EnhancedFilament() { cleanup(); }

void EnhancedFilament::draw(float) {
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glDrawArrays(GL_LINES, 0, 2);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}


void EnhancedFilament::cleanup() {
  glDeleteBuffers(1, &VBO);
}

void EnhancedFilament::setupVectors() {
  position.push_back(p0.x);
  position.push_back(p0.y);
  position.push_back(p0.z);
  position.push_back(p3.x);
  position.push_back(p3.y);
  position.push_back(p3.z);
}

void EnhancedFilament::setupObjects() {
  glGenBuffers(1, &VBO);
  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, position.size() * sizeof(float),
               position.data(), GL_DYNAMIC_DRAW);
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);
}
