#pragma once
#include "abstract/primitive.hpp"
#include "dataObjects/AnimationData.hpp"
#include "dataObjects/ConeData.hpp"
#include <glm/glm.hpp>
#include <memory>
#include <vector>

class Cone : public Primitive {
public:
  Cone(std::unique_ptr<ConeData> coneData,
       std::shared_ptr<AnimationData> animationData, unsigned int VAO);
  ~Cone();
  Cone(const Cone &other);
  Cone &operator=(const Cone &other);
  void draw(float time) override;
  const ConeData *getConeData() const { return coneData.get(); }
	std::shared_ptr<AnimationData> getAnimationData() const { return animationData; }
private:
  unsigned int EBO;
  const unsigned int stackCount = 6;
  const unsigned int sectorCount = 16;
  float PI;
  std::unique_ptr<ConeData> coneData;
	std::shared_ptr<AnimationData> animationData;
  std::vector<unsigned int> indices;
  void cleanup();
  void setupVectors() override;
  void setupObjects() override;
  void recomputeVectors(float time);
};
