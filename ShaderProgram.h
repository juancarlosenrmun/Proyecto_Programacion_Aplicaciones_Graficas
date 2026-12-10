//
// Created by Juank on 09/10/2026.
//

#ifndef PROYECTO_PAG_SHADERPROGRAM_H
#define PROYECTO_PAG_SHADERPROGRAM_H
#include "glad/glad.h"
#include <string>
#include <stdexcept>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace PAG {
    class ShaderProgram {
        private:
            GLuint idVS = 0; ///< Identificador del Vertex Shader
            GLuint idFS = 0; ///< Identificador del Fragment Shader
            GLuint idSP = 0; ///< Identificador del Shader Program

            //Funciones auxiliares
            std::string cargarArchivoTexto(const std::string& rutaArchivo);
            void comprobarCompilacionShader(GLuint shader, const std::string &tipoShader);
            void comprobarEnlazadoProgram(GLuint program);
            void liberarRecursos();
        public:
            ShaderProgram();
            ~ShaderProgram();

            // Deshabilitar copia para evitar borrados duplicados de recursos OpenGL
            ShaderProgram(const ShaderProgram&) = delete;
            ShaderProgram& operator=(const ShaderProgram&) = delete;

            // Cargar, compilar y enlazar desde archivos .glsl
            void cargarDesdeArchivos(const std::string& nombreBase);

            // Activa el shader program en la GPU (glUseProgram)
            void activar() const;

            // Subrutinas
            bool tieneSubrutinaFragmento(const std::string& nombre) const;
            void seleccionarSubrutinaFragmento(const std::string& nombre) const;

            // Consulta si el programa está compilado y listo
            bool estaListo() const { return idSP != 0; }

            GLuint getIdProgram() const { return idSP; }

            void setUniformMat4(const std::string& nombre, const glm::mat4& matriz) const;
            void setUniformVec3(const std::string& nombre, const glm::vec3& vector) const;
            void setUniformFloat(const std::string& nombre, float valor) const;
            void setUniformInt(const std::string& nombre, int valor) const;

    };
}



#endif //PROYECTO_PAG_SHADERPROGRAM_H
