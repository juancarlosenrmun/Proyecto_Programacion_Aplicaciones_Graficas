#include "Textura.h"
#include "lodepng.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <vector>
namespace PAG
{
    Textura::Textura(const std::string& ruta) {
        std::vector<unsigned char> pixeles;
        unsigned ancho = 0;
        unsigned alto = 0;
        const unsigned error = lodepng::decode(pixeles, ancho, alto, ruta); //Establecemos dimensiones y pixeles de la imagen

        if (error != 0) {
            throw std::runtime_error(
                "Error al cargar " + ruta + ": " + lodepng_error_text(error));
        }

        GLint limite = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &limite); //Establecemos límite de ancho/alto
        if (ancho > static_cast<unsigned>(limite) ||
            alto > static_cast<unsigned>(limite)) {
            throw std::runtime_error("El PNG supera el tamano maximo de textura: " + ruta);
        }

        const std::size_t bytesFila = static_cast<std::size_t>(ancho) * 4;
        for (unsigned y = 0; y < alto / 2; ++y) {
            auto* arriba = pixeles.data() + y * bytesFila;
            auto* abajo = pixeles.data() + (alto - 1 - y) * bytesFila;
            std::swap_ranges(arriba, arriba + bytesFila, abajo);
        }

        GLint texturaAnterior = 0;
        glGetIntegerv(GL_TEXTURE_BINDING_2D, &texturaAnterior);
        glGenTextures(1, &id);
        if (id == 0) {
            throw std::runtime_error("No se pudo crear la textura: " + ruta);
        }

        glBindTexture(GL_TEXTURE_2D, id);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, static_cast<GLsizei>(ancho),
                     static_cast<GLsizei>(alto), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                     pixeles.data());

        GLint anchoSubido = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &anchoSubido);
        if (anchoSubido != 0) {
            glGenerateMipmap(GL_TEXTURE_2D);
        }
        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(texturaAnterior));

        if (anchoSubido == 0) {
            glDeleteTextures(1, &id);
            throw std::runtime_error("No se pudo subir la textura a OpenGL: " + ruta);
        }
    }
}