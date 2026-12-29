
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "header/shader.h"

// read a shader file and replace #include "xxx" with the content of xxx
static void read_shader_file(const std::string& filepath, std::stringstream& ss, int depth){
    if (depth > 16) {
        std::cout << "#include nested too deep (does a file include itself?): " << filepath << std::endl;
        return;
    }
    std::ifstream fs(filepath);
    if (!fs) {
        std::cout << "cannot open " << filepath << std::endl;
        return;
    }
    std::string dir = filepath.substr(0, filepath.find_last_of("/\\") + 1);
    std::string s;
    while (getline(fs, s)) {
        size_t pos = s.find("#include \"");
        if (pos != std::string::npos && pos == s.find_first_not_of(" \t")) {
            std::string includePath = dir + s.substr(pos + 10, s.find('"', pos + 10) - (pos + 10));
            read_shader_file(includePath, ss, depth + 1);
            continue;
        }
        ss << s << "\n";
    }
}

shader_program_t::shader_program_t(){
    program_handle = 0;
}

shader_program_t::~shader_program_t(){
}

void shader_program_t::create(){
    program_handle = glCreateProgram();
}

void shader_program_t::add_shader(std::string& filepath, unsigned int type){

    // compile and add shader to program


    std::stringstream ss;
    read_shader_file(filepath, ss, 0);
    std::string temp = ss.str();
    const char *source = temp.c_str();

    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    int success;
    char infoLog[512];
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::" << filepath << "::COMPILATION_FAILED\n"
                  << infoLog << std::endl;
        return;
    }
    shader_handles.push_back(shader);
}

void shader_program_t::link_shader(){

    // attach the compiles shader to program
    for(auto shader_handle: shader_handles){
        glAttachShader(program_handle, shader_handle);
    }
    // link the attached shader to program
    glLinkProgram(program_handle);
    int success = 0;
    glGetProgramiv(program_handle, GL_LINK_STATUS, &success);

    if (!success) {
        int maxLength = 0;
        glGetProgramiv(program_handle, GL_INFO_LOG_LENGTH, &maxLength);

        // The maxLength includes the NULL character
        char *infoLog = (char *)malloc(sizeof(char) * (maxLength));
        glGetProgramInfoLog(program_handle, maxLength, &maxLength, infoLog);

        // We don't need the program anymore.
        glDeleteProgram(program_handle);

        // Don't leak shaders either.
        for(auto shader_handle: shader_handles)
            glDeleteShader(shader_handle);

        puts(infoLog);
        free(infoLog);
    }

    // detach the shader once linked
    for(auto shader_handle: shader_handles){
        glDetachShader(program_handle, shader_handle);
    }
}

void shader_program_t::use(){
    glUseProgram(program_handle);
}

void shader_program_t::release(){
    glUseProgram(0);
}

void shader_program_t::set_uniform_value(const char* name, const glm::mat4 &mat){
    unsigned int loc = glGetUniformLocation(program_handle, name);
    glUniformMatrix4fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
}

void shader_program_t::set_uniform_value(const char* name, const glm::mat3 &mat){
    unsigned int loc = glGetUniformLocation(program_handle, name);
    glUniformMatrix3fv(loc, 1, GL_FALSE, glm::value_ptr(mat));
}

void shader_program_t::set_uniform_value(const char* name, const glm::vec3& vec){
    unsigned int loc = glGetUniformLocation(program_handle, name);
    glUniform3fv(loc, 1, glm::value_ptr(vec));

}

void shader_program_t::set_uniform_value(const char* name, const glm::vec2& vec){
    glUniform2fv(glGetUniformLocation(program_handle, name), 1, glm::value_ptr(vec));
}

void shader_program_t::set_uniform_value(const char* name, const glm::vec4& vec){
    glUniform4fv(glGetUniformLocation(program_handle, name), 1, glm::value_ptr(vec));
}

void shader_program_t::set_uniform_value(const char* name, const float value){
    unsigned int loc = glGetUniformLocation(program_handle, name);
    glUniform1f(loc, value);
}

void shader_program_t::set_uniform_value(const char* name, const int value){
    unsigned int loc = glGetUniformLocation(program_handle, name);
    glUniform1i(loc, value);
}
