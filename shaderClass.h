
#pragma once

#include <glad/glad.h>
#include <string>

std::string get_file_contents(const char* fileName);

class Shader {
public:
    GLuint ID;

    Shader(const char* vertexFile, const char* fragmentFile);
    ~Shader();

    // Prevent copying Shader objects
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void Activate();
    void Delete();

    bool IsValid() const;

private:
    GLuint compileShader(
        GLenum shaderType,
        const std::string& source,
        const char* shaderName
    );

    bool linkProgram(GLuint vertexShader, GLuint fragmentShader);
};
