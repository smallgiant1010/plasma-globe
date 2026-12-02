#include "filament.hpp"
#include <functional>
#include <glad/glad.h>
#include <utility>
#include <cmath>

Filament::Filament(const std::vector<std::function<float(float)>> &basis,
                   std::unique_ptr<BezierData> bezierData,
                   std::shared_ptr<AnimationData> animationData,
                   unsigned int VAO) {
  this->basis = &basis;
  this->bezierData = std::move(bezierData);
  this->animationData = animationData;
  this->VAO = VAO;
  setupVectors();
  setupObjects();
}

Filament::~Filament() { cleanup(); }

Filament::Filament(const Filament &other) {
  this->basis = other.basis;
  this->bezierData = std::make_unique<BezierData>(*other.bezierData);
  this->animationData = other.animationData;
  this->VAO = other.VAO;
  setupVectors();
  setupObjects();
}

Filament &Filament::operator=(const Filament &other) {
  if (this != &other) {
    cleanup();
    position.clear();
    this->basis = other.basis;
    this->bezierData = std::make_unique<BezierData>(*other.bezierData);
		this->animationData = other.animationData;
    this->VAO = other.VAO;
    setupVectors();
    setupObjects();
  }
  return *this;
}

void Filament::draw(float time) {
	recomputeVectors(time);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferSubData(GL_ARRAY_BUFFER, 0, position.size() * sizeof(float), position.data());
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float), (void *)0);
  glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 7 * sizeof(float),
                        (void *)(6 * sizeof(float)));
  glDrawArrays(GL_TRIANGLE_STRIP, 0, static_cast<GLsizei>(position.size() / 7));
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Filament::cleanup() { glDeleteBuffers(1, &VBO); }

void Filament::setupVectors() {
  const glm::vec3 p0 = bezierData->p0;
  const glm::vec3 p1 = bezierData->p1;
  const glm::vec3 p2 = bezierData->p2;
  const glm::vec3 p3 = bezierData->p3;

  auto addVertex = [this](const glm::vec3 &p, const glm::vec3 &d,
                          float t) -> void {
    this->position.push_back(p.x);
    this->position.push_back(p.y);
    this->position.push_back(p.z);
    this->position.push_back(d.x);
    this->position.push_back(d.y);
    this->position.push_back(d.z);
    this->position.push_back(t);
  };

  for (unsigned int i{}; i <= bezierData->segments; ++i) {
    float t = static_cast<float>(i) / bezierData->segments;
    float b0 = basis->at(0)(t);
    float b1 = basis->at(1)(t);
    float b2 = basis->at(2)(t);
    float b3 = basis->at(3)(t);
    glm::vec3 point = b0 * p0 + b1 * p1 + b2 * p2 + b3 * p3;
    float d0 = basis->at(4)(t);
    float d1 = basis->at(5)(t);
    float d2 = basis->at(6)(t);
    glm::vec3 tangent = d0 * (p1 - p0) + d1 * (p2 - p1) + d2 * (p3 - p2);
    addVertex(point, tangent, t);
    addVertex(point, tangent, t);
  }
}

void Filament::setupObjects() {
  glGenBuffers(1, &VBO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, position.size() * sizeof(float),
               position.data(), GL_DYNAMIC_DRAW);

  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Filament::recomputeVectors(float time) {
	// obtain wave values to figure out where sphere surface points end up
	glm::vec3 baseDir = glm::normalize(bezierData->p3 - bezierData->p0);
	glm::vec3 reference = std::abs(baseDir.y) > 0.999f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
	glm::vec3 U = glm::normalize(glm::cross(reference, baseDir));
	glm::vec3 V = glm::normalize(glm::cross(baseDir, U));
	glm::vec3 waveU = U * animationData->amplitudeU * std::sin(animationData->frequencyU * time + animationData->phaseU);
	glm::vec3 waveV = V * animationData->amplitudeV * std::sin(animationData->frequencyV * time + animationData->phaseV);
	glm::vec3 newDir = glm::normalize(baseDir + waveU + waveV);
	
	// compute new points after filament has been moved
	glm::vec3 p0 = animationData->innerRadius * newDir;
	glm::vec3 p3 = animationData->outerRadius * newDir;

	// calculate displacement of points
	glm::vec3 delta0 = p0 - bezierData->p0;
	glm::vec3 delta3 = p3 - bezierData->p3;

	// project the points onto the straight line formed by p0 and p3
	float weight1 = glm::dot(bezierData->p1 - bezierData->p0, baseDir) / glm::length(bezierData->p3 - bezierData->p0);
	float weight2 = glm::dot(bezierData->p2 - bezierData->p0, baseDir) / glm::length(bezierData->p3 - bezierData->p0);
	
	// interpolation to figure out how much the control point needs to move based on endpoints
	glm::vec3 p1 = bezierData->p1 + glm::mix(delta0, delta3, weight1);
	glm::vec3 p2 = bezierData->p2 + glm::mix(delta0, delta3, weight2);

	// recompute positions vector
	auto replaceVertex = [this](const glm::vec3 &p, const glm::vec3 &d, float t, unsigned int i) -> void {
		this->position[i] = t;
		this->position[i - 1] = d.z;
		this->position[i - 2] = d.y;
		this->position[i - 3] = d.x;
		this->position[i - 4] = p.z;
		this->position[i - 5] = p.y;
		this->position[i - 6] = p.x;
	};
	
  for (unsigned int i{}, j = 6; i <= bezierData->segments && j + 7 < position.size(); ++i, j += 14) {
    float t = static_cast<float>(i) / bezierData->segments;
    float b0 = basis->at(0)(t);
    float b1 = basis->at(1)(t);
    float b2 = basis->at(2)(t);
    float b3 = basis->at(3)(t);
    glm::vec3 point = b0 * p0 + b1 * p1 + b2 * p2 + b3 * p3;
    float d0 = basis->at(4)(t);
    float d1 = basis->at(5)(t);
    float d2 = basis->at(6)(t);
    glm::vec3 tangent = d0 * (p1 - p0) + d1 * (p2 - p1) + d2 * (p3 - p2);
    replaceVertex(point, tangent, t, j);
    replaceVertex(point, tangent, t, j + 7);
  }
}










