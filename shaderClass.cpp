
#include "shaderClass.h"

#include <fstream>
#include <sstream>
#include <iostream>

// Read shader source from file
std::string get_file_contents(const char* filename)
{
    if (filename == nullptr) {
        std::cerr << "Shader filename is null.\n";
        return "";
    }

    std::ifstream in(filename, std::ios::binary);

    if (!in.is_open()) {
        std::cerr << "Cannot open shader file: "
                  << filename << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << in.rdbuf();

    if (in.bad()) {
        std::cerr << "Error while reading shader file: "
                  << filename << std::endl;
        return "";
    }

    return buffer.str();
}

// Compile Vertex or Fragment Shader
GLuint Shader::compileShader(
    GLenum shaderType,
    const std::string& source,
    const char* shaderName
) {
    GLuint shader = glCreateShader(shaderType);

    if (shader == 0) {
        std::cerr << "Failed to create "
                  << shaderName << std::endl;
        return 0;
    }

    const char* shaderSource = source.c_str();

    glShaderSource(shader, 1, &shaderSource, nullptr);
    glCompileShader(shader);

    GLint success = GL_FALSE;

    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (success == GL_FALSE) {

        GLint logLength = 0;

        glGetShaderiv(
            shader,
            GL_INFO_LOG_LENGTH,
            &logLength
        );

        std::string errorLog(
            logLength > 0 ? logLength : 1,
            '\0'
        );

        glGetShaderInfoLog(
            shader,
            logLength,
            nullptr,
            &errorLog[0]
        );

        std::cerr << shaderName
                  << " Compilation Failed:\n"
                  << errorLog << std::endl;

        glDeleteShader(shader);

        return 0;
    }

    std::cout << shaderName
              << " compiled successfully.\n";

    return shader;
}

// Link Vertex and Fragment Shaders
bool Shader::linkProgram(
    GLuint vertexShader,
    GLuint fragmentShader
) {
    ID = glCreateProgram();

    if (ID == 0) {
        std::cerr << "Failed to create Shader Program.\n";
        return false;
    }

    glAttachShader(ID, vertexShader);
    glAttachShader(ID, fragmentShader);

    glLinkProgram(ID);

    GLint success = GL_FALSE;

    glGetProgramiv(ID, GL_LINK_STATUS, &success);

    if (success == GL_FALSE) {

        GLint logLength = 0;

        glGetProgramiv(
            ID,
            GL_INFO_LOG_LENGTH,
            &logLength
        );

        std::string errorLog(
            logLength > 0 ? logLength : 1,
            '\0'
        );

        glGetProgramInfoLog(
            ID,
            logLength,
            nullptr,
            &errorLog[0]
        );

        std::cerr << "Shader Linking Failed:\n"
                  << errorLog << std::endl;

        glDeleteProgram(ID);
        ID = 0;

        return false;
    }

    std::cout << "Shader Program linked successfully.\n";

    return true;
}

// Constructor
Shader::Shader(
    const char* vertexFile,
    const char* fragmentFile
) : ID(0) {

    std::string vertexCode =
        get_file_contents(vertexFile);

    std::string fragmentCode =
        get_file_contents(fragmentFile);

    if (vertexCode.empty() || fragmentCode.empty()) {
        std::cerr << "Shader initialization failed: "
                  << "Source file is empty or missing.\n";
        return;
    }

    GLuint vertexShader = compileShader(
        GL_VERTEX_SHADER,
        vertexCode,
        "Vertex Shader"
    );

    if (vertexShader == 0) {
        return;
    }

    GLuint fragmentShader = compileShader(
        GL_FRAGMENT_SHADER,
        fragmentCode,
        "Fragment Shader"
    );

    if (fragmentShader == 0) {
        glDeleteShader(vertexShader);
        return;
    }

    linkProgram(vertexShader, fragmentShader);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
}

// Destructor
Shader::~Shader() {
    Delete();
}

// Activate Shader Program
void Shader::Activate() {

    if (ID != 0) {
        glUseProgram(ID);
    }
}

// Delete Shader Program
void Shader::Delete() {

    if (ID != 0) {
        glDeleteProgram(ID);
        ID = 0;
    }
}

// Check Shader validity
bool Shader::IsValid() const {
    return ID != 0;
}
