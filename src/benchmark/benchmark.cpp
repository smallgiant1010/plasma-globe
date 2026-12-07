#include "benchmark.hpp"

Benchmark::Benchmark(float benchmarkInterval) {
  this->benchmarkInterval = benchmarkInterval;
  glGenQueries(QUERY_COUNT, timerQueries);
}

Benchmark::~Benchmark() { glDeleteQueries(QUERY_COUNT, timerQueries); }

Benchmark::Benchmark(const Benchmark &other) {
  clearAllStatistics();
  this->benchmarkInterval = other.benchmarkInterval;
  glGenQueries(QUERY_COUNT, timerQueries);
}

Benchmark &Benchmark::operator=(const Benchmark &other) {
  if (this != &other) {
    clearAllStatistics();
    this->benchmarkInterval = other.benchmarkInterval;
    glGenQueries(QUERY_COUNT, timerQueries);
  }

  return *this;
}

void Benchmark::startCPUClock() { start = Clock::now(); }

float Benchmark::endCPUClock() {
  end = Clock::now();
  float elapsed = std::chrono::duration<float, std::milli>(end - start).count();
  cpuSum += elapsed;
  ++CPUSampleCount;
  return elapsed;
}

void Benchmark::startGPUClock() {
  glBeginQuery(GL_TIME_ELAPSED, timerQueries[currentQuery]);
}

void Benchmark::endGPUClock() {
  glEndQuery(GL_TIME_ELAPSED);
  pendingQueries[currentQuery] = true;
  advanceGPUQuery();
}

void Benchmark::calculateDrawTime(float currentFrame) {
  collectGPUResults();
  if (currentFrame - lastBenchmarkUpdate >= benchmarkInterval) {
    if (CPUSampleCount > 0) {
      cpuDrawTime = cpuSum / CPUSampleCount;
      CPUSampleCount = 0;
      cpuSum = 0.0;
    }
    if (GPUSampleCount > 0) {
      gpuDrawTime = gpuSum / GPUSampleCount;
      GPUSampleCount = 0;
      gpuSum = 0.0;
    }
    lastBenchmarkUpdate = currentFrame;
  }
}

void Benchmark::collectGPUResults() {
  for (unsigned int i{}; i < QUERY_COUNT; ++i) {
    GLuint available{};
    glGetQueryObjectuiv(timerQueries[i], GL_QUERY_RESULT_AVAILABLE, &available);
    if (!available)
      continue;

    glGetQueryObjectui64v(timerQueries[i], GL_QUERY_RESULT,
                          &elapsedNanoSeconds);
    gpuSum += elapsedNanoSeconds / 1'000'000.0;
    ++GPUSampleCount;
    pendingQueries[i] = false;
  }
}

void Benchmark::advanceGPUQuery() {
  while (pendingQueries[currentQuery])
    currentQuery = (currentQuery + 1) % QUERY_COUNT;
}

void Benchmark::clearAllStatistics() {
  CPUSampleCount = GPUSampleCount = 0;
  cpuDrawTime = gpuDrawTime = lastBenchmarkUpdate = 0.0f;
  cpuSum = gpuSum = 0.0;
  elapsedNanoSeconds = {};
  start = {};
  end = {};
}
