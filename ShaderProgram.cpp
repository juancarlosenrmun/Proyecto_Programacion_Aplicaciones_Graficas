//
// Created by Juank on 09/10/2026.
//

#include "ShaderProgram.h"

#include <fstream>
#include <sstream>

namespace PAG {
    ShaderProgram::ShaderProgram() = default;

    ShaderProgram::~ShaderProgram() {
        liberarRecursos();
    }

    void ShaderProgram::liberarRecursos() {
        if (idVS != 0) { glDeleteShader(idVS); idVS = 0; }
        if (idFS != 0) { glDeleteShader(idFS); idFS = 0; }
        if (idSP != 0) { glDeleteProgram(idSP); idSP = 0; }
    }

    std::string ShaderProgram::cargarArchivoTexto(const std::string& rutaArchivo) {
        std::ifstream archivo(rutaArchivo);
        if (!archivo.is_open()) {
            throw std::runtime_error("No se pudo abrir el archivo de shader: " + rutaArchivo);
        }
        std::stringstream buffer;
        buffer << archivo.rdbuf();
        return buffer.str();
    }

    void ShaderProgram::comprobarCompilacionShader(GLuint shader, const std::string& tipoShader) {
        GLint compilado = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compilado);

        if (compilado == GL_FALSE) {
            GLint logLength = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);

            std::string logMsg(logLength, '\0');
            glGetShaderInfoLog(shader, logLength, &logLength, &logMsg[0]);

            throw std::runtime_error("Error al compilar " + tipoShader + ":\n" + logMsg);
        }
    }

    void ShaderProgram::comprobarEnlazadoProgram(GLuint program) {
        GLint enlazado = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &enlazado);

        if (enlazado == GL_FALSE) {
            GLint logLength = 0;
            glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);

            std::string logMsg(logLength, '\0');
            glGetProgramInfoLog(program, logLength, &logLength, &logMsg[0]);

            throw std::runtime_error("Error al enlazar el Shader Program:\n" + logMsg);
        }
    }

    void ShaderProgram::cargarDesdeArchivos(const std::string& nombreBase) {
        std::string rutaVS = nombreBase + "-vs.glsl";
        std::string rutaFS = nombreBase + "-fs.glsl";

        std::string codigoVS = cargarArchivoTexto(rutaVS);
        std::string codigoFS = cargarArchivoTexto(rutaFS);

        // El programa anterior sigue disponible si falla la compilación o el enlace.
        ShaderProgram candidato;

        candidato.idVS = glCreateShader(GL_VERTEX_SHADER);
        const GLchar* fuenteVS = codigoVS.c_str();
        glShaderSource(candidato.idVS, 1, &fuenteVS, nullptr);
        glCompileShader(candidato.idVS);
        comprobarCompilacionShader(candidato.idVS, "Vertex Shader (" + rutaVS + ")");

        candidato.idFS = glCreateShader(GL_FRAGMENT_SHADER);
        const GLchar* fuenteFS = codigoFS.c_str();
        glShaderSource(candidato.idFS, 1, &fuenteFS, nullptr);
        glCompileShader(candidato.idFS);
        comprobarCompilacionShader(candidato.idFS, "Fragment Shader (" + rutaFS + ")");

        candidato.idSP = glCreateProgram();
        glAttachShader(candidato.idSP, candidato.idVS);
        glAttachShader(candidato.idSP, candidato.idFS);
        glLinkProgram(candidato.idSP);
        comprobarEnlazadoProgram(candidato.idSP);

        std::swap(idVS, candidato.idVS);
        std::swap(idFS, candidato.idFS);
        std::swap(idSP, candidato.idSP);
    }

    void ShaderProgram::activar() const {
        if (idSP != 0) {
            glUseProgram(idSP);
        }
    }

    void ShaderProgram::setUniformMat4(const std::string& nombre, const glm::mat4& matriz) const {
        if (idSP != 0) {
            GLint location = glGetUniformLocation(idSP, nombre.c_str());
            if (location != -1) {
                glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(matriz));
            }
        }
    }

    bool ShaderProgram::tieneSubrutinaFragmento(const std::string& nombre) const {
        if (!estaListo()) return false;

        GLint ubicaciones = 0;
        glGetProgramStageiv(idSP, GL_FRAGMENT_SHADER,
                            GL_ACTIVE_SUBROUTINE_UNIFORM_LOCATIONS, &ubicaciones);
        return ubicaciones == 1 &&
               glGetSubroutineIndex(idSP, GL_FRAGMENT_SHADER, nombre.c_str()) != GL_INVALID_INDEX;
    }

    void ShaderProgram::seleccionarSubrutinaFragmento(const std::string& nombre) const {
        const GLuint indice = glGetSubroutineIndex(idSP, GL_FRAGMENT_SHADER, nombre.c_str());
        if (indice == GL_INVALID_INDEX) {
            throw std::runtime_error("Subrutina de fragmentos desconocida: " + nombre);
        }

        glUniformSubroutinesuiv(GL_FRAGMENT_SHADER, 1, &indice);
    }

    void ShaderProgram::setUniformVec3(const std::string& nombre, const glm::vec3& vector) const {
        if (idSP == 0) return;
        GLint location = glGetUniformLocation(idSP, nombre.c_str());
        if (location != -1) {
            glUniform3fv(location, 1, glm::value_ptr(vector));
        }
    }

    void ShaderProgram::setUniformFloat(const std::string& nombre, float valor) const {
        if (idSP == 0) return;
        GLint location = glGetUniformLocation(idSP, nombre.c_str());
        if (location != -1) {
            glUniform1f(location, valor);
        }
    }

    void ShaderProgram::setUniformInt(const std::string& nombre, int valor) const {
        if (idSP == 0) return;

        const GLint ubicacion = glGetUniformLocation(idSP, nombre.c_str());
        if (ubicacion != -1) glUniform1i(ubicacion, valor);
    }
}
