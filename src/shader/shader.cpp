#include "shader.hpp"
#include <fstream>
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <sstream>

#define MAX_LOG_SIZE 512

Shader::Shader(const std::string &vertexPath, const std::string &fragmentPath,
               const std::string &geometryPath) {
  std::ifstream in_str_vertex, in_str_fragment, in_str_geometry;
  std::string vertexCode, fragmentCode, geometryCode;
  try {
    in_str_vertex.open(vertexPath);
    in_str_fragment.open(fragmentPath);

    std::stringstream vertexStream, fragmentStream, geometryStream;
    vertexStream << in_str_vertex.rdbuf();
    fragmentStream << in_str_fragment.rdbuf();

    in_str_vertex.close();
    in_str_fragment.close();

    vertexCode = vertexStream.str();
    fragmentCode = fragmentStream.str();

    if (!geometryPath.empty()) {
      in_str_geometry.open(geometryPath);
      geometryStream << in_str_geometry.rdbuf();
      geometryCode = geometryStream.str();
      in_str_geometry.close();
      geometryCode = geometryStream.str();
    }
  } catch (std::ifstream::failure e) {
    std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ:\n"
              << e.what() << std::endl;
  }

  const char *vertexSource = vertexCode.c_str();
  const char *fragmentSource = fragmentCode.c_str();

  constexpr int n = 3;
  unsigned int shaderIDs[n];

  setupShader(GL_VERTEX_SHADER, vertexSource, &shaderIDs[0]);
  setupShader(GL_FRAGMENT_SHADER, fragmentSource, &shaderIDs[1]);

  if (!geometryPath.empty()) {
    const char *geometrySource = geometryCode.c_str();
    setupShader(GL_GEOMETRY_SHADER, geometrySource, &shaderIDs[2]);
  }

  setupShaderProgram(shaderIDs, n - (geometryPath.empty()));
}

Shader::~Shader() { glDeleteProgram(shaderID); }

void Shader::use() const { glUseProgram(shaderID); }

void Shader::setInt(const std::string &uniformName, int val) const {
  glUniform1i(glGetUniformLocation(shaderID, uniformName.c_str()), val);
}

void Shader::setBool(const std::string &uniformName, bool val) const {
  glUniform1i(glGetUniformLocation(shaderID, uniformName.c_str()), (int)val);
}

void Shader::setFloat(const std::string &uniformName, float val) const {
  glUniform1f(glGetUniformLocation(shaderID, uniformName.c_str()), val);
}

void Shader::setVec3(const std::string &uniformName, glm::vec3 val) const {
  glUniform3fv(glGetUniformLocation(shaderID, uniformName.c_str()), 1,
               glm::value_ptr(val));
}

void Shader::setMat4(const std::string &uniformName, glm::mat4 val) const {
  glUniformMatrix4fv(glGetUniformLocation(shaderID, uniformName.c_str()), 1,
                     GL_FALSE, glm::value_ptr(val));
}

void Shader::setupShader(int shaderType, const char *shaderSource,
                         unsigned int *id) const {
  char infoLog[MAX_LOG_SIZE];
  *id = glCreateShader(shaderType);
  int success{};
  glShaderSource(*id, 1, &shaderSource, NULL);
  glCompileShader(*id);
  glGetShaderiv(*id, GL_COMPILE_STATUS, &success);
  if (!success) {
    glGetShaderInfoLog(*id, MAX_LOG_SIZE, NULL, infoLog);
    std::cout << "ERROR::SHADER::COMPILATION_FAILED:\n" << infoLog << std::endl;
  }
}

void Shader::setupShaderProgram(unsigned int *shaderIDs, int n) {

  char infoLog[MAX_LOG_SIZE];
  int success{};
  shaderID = glCreateProgram();
  for (int i{}; i < n; ++i) {
    glAttachShader(shaderID, shaderIDs[i]);
  }
  glLinkProgram(shaderID);
  glGetProgramiv(shaderID, GL_LINK_STATUS, &success);
  if (!success) {
    glGetProgramInfoLog(shaderID, MAX_LOG_SIZE, NULL, infoLog);
    std::cout << "ERROR::PROGRAM::LINKING_FAILED:\n" << infoLog << std::endl;
  }

  for (int i{}; i < n; ++i)
    glDeleteShader(shaderIDs[i]);
}
