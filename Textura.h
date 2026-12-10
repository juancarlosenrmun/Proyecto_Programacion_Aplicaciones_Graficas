#ifndef PROYECTO_PAG_TEXTURA_H
#define PROYECTO_PAG_TEXTURA_H
#pragma once

#include <glad/glad.h>
#include <string>


namespace PAG
{
    class Textura{
        private:
            GLuint id = 0;
        public:
            explicit Textura(const std::string& ruta);
            ~Textura();



    };
}


#endif //PROYECTO_PAG_TEXTURA_H
