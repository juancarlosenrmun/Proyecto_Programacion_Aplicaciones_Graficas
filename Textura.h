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

            //Evitamos copias implicitas para evitar que un objeto liberie el mismo id simultaneamente de forma no intencional
            Textura(const Textura& orig) = delete;
            Textura& operator=(const Textura& orig) = delete;

            void activar(GLuint unidad) const;



    };
}


#endif //PROYECTO_PAG_TEXTURA_H
