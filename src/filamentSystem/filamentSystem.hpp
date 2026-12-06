#pragma once

#include "cone/cone.hpp"
#include "dataObjects/AnimationData.hpp"
#include "dataObjects/SystemConfiguration.hpp"
#include "enhancedFilament/enhancedFilament.hpp"
#include "filament/filament.hpp"
#include <functional>
#include <glm/glm.hpp>
#include <memory>
#include <random>
#include <unordered_map>
#include <utility>
#include <vector>

class FilamentSystem {
public:
  FilamentSystem(SystemConfiguration *sysConfig, float innerRadius,
                 float outerRadius, unsigned int segments = 32);
  ~FilamentSystem();
  FilamentSystem(const FilamentSystem &other);
  FilamentSystem &operator=(const FilamentSystem &other);
  void drawFilaments(float time) const;
  void drawEnhancedFilaments(float time) const;
  void drawContactSpots(float time, bool drawEnhancedCones) const;
  bool checkFilamentCount();
  void createEnhancedFilament(float innerRadius, float outerRadius);
  void createDetailedFilament(float innerRadius, float outerRadius);
	void destroyEnhancedFilament();
  void destroyDetailedFilament();
  SystemConfiguration *getConfig() { return sysConfig; }

private:
  unsigned int filamentVAO;
  unsigned int coneVAO;
  unsigned int enhancedFilamentVAO;
  unsigned int segments;
  float innerRadius;
  float outerRadius;
  SystemConfiguration *sysConfig;
  std::unordered_map<std::unique_ptr<Filament>,
                     std::pair<std::unique_ptr<Cone>, std::unique_ptr<Cone>>>
      detailedFilaments;
  std::unordered_map<std::unique_ptr<EnhancedFilament>,
                     std::pair<std::unique_ptr<Cone>, std::unique_ptr<Cone>>>
      enhancedFilaments;
  std::vector<std::function<float(float)>> basis;
  std::mt19937 generator{std::random_device{}()};
  void cleanup();
  void setupObjects();
  float randomFloat(float min, float max);
  std::pair<glm::vec3, glm::vec3> randomSpherePoints(float innerRadius,
                                                     float outerRadius);
  std::unique_ptr<Filament>
  addFilament(glm::vec3 p0, glm::vec3 p3,
              std::shared_ptr<AnimationData> animationData);
  std::unique_ptr<Cone>
  addContactSpot(glm::vec3 p, glm::vec3 d, float sphereRadius,
                 float contactRadius,
                 std::shared_ptr<AnimationData> animationData);
};
