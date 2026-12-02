#pragma once
#include "abstract/primitive.hpp"
#include <functional>
#include <vector>
#include <memory>
#include "dataObjects/BezierData.hpp"
#include "dataObjects/AnimationData.hpp"

class Filament : public Primitive {
public:
  Filament(const std::vector<std::function<float(float)>> &basis, std::unique_ptr<BezierData> bezierData, std::shared_ptr<AnimationData> animationData, unsigned int VAO);
  ~Filament() override;
  Filament(const Filament &other);
  Filament& operator=(const Filament& other);
  const BezierData *getBezierData() const { return bezierData.get(); }
	std::shared_ptr<AnimationData> getAnimationData() const { return animationData; }
  void draw(float time) override;
private:
	std::unique_ptr<BezierData> bezierData;
	std::shared_ptr<AnimationData> animationData;
  const std::vector<std::function<float(float)>> *basis;
  void cleanup();
  void setupVectors() override;
  void setupObjects() override;
  void recomputeVectors(float time);
};
