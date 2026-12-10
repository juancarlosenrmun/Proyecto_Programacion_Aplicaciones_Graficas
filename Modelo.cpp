//
// Created by Juank on 23/10/2026.
//
#define TINYOBJLOADER_IMPLEMENTATION
#include "tiny_obj_loader.h"
#include "Modelo.h"
#include <stdexcept>
#include <cstddef>

namespace PAG {

    Modelo::Modelo(const std::string& rutaArchivo) {
        size_t posSlash = rutaArchivo.find_last_of("/\\");
        nombre = (posSlash != std::string::npos) ? rutaArchivo.substr(posSlash + 1) : rutaArchivo;

        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;
        std::string warn, err;

        // Carga del archivo OBJ
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &warn, &err, rutaArchivo.c_str());

        if (!ret) {
            throw std::runtime_error("Error al cargar OBJ: " + err + warn);
        }

        std::vector<Vertice> verticesTotales;
        std::vector<GLuint> indicesTotales;
        GLuint idx = 0;
        bool uvCompletas = true;

        // Recorremos todas las formas (shapes) del modelo
        for (const auto& shape : shapes) {
            const auto& indices = shape.mesh.indices;
            if (indices.size() % 3 != 0) {
                throw std::runtime_error("La malla OBJ no está triangulada.");
            }

            for (std::size_t i = 0; i < indices.size(); i += 3) {
                Vertice triangulo[3]{};
                bool necesitaNormal[3]{};

                for (std::size_t j = 0; j < 3; ++j) {
                    const auto& indice = indices[i + j];
                    auto& vertice = triangulo[j];
                    if (indice.vertex_index < 0 ||
                        static_cast<std::size_t>(indice.vertex_index) >= attrib.vertices.size() / 3) {
                        throw std::runtime_error("Índice de posición inválido en el OBJ.");
                    }

                    const auto basePos = 3 * static_cast<std::size_t>(indice.vertex_index);
                    vertice.posicion = glm::vec3(attrib.vertices[basePos], attrib.vertices[basePos + 1],
                                                 attrib.vertices[basePos + 2]);
                    if (indice.normal_index >= 0 &&
                        static_cast<std::size_t>(indice.normal_index) < attrib.normals.size() / 3) {
                        const auto baseNormal = 3 * static_cast<std::size_t>(indice.normal_index);
                        vertice.normal = glm::vec3(attrib.normals[baseNormal], attrib.normals[baseNormal + 1],
                                                  attrib.normals[baseNormal + 2]);
                    }
                    if (indice.texcoord_index >= 0 && static_cast<std::size_t>(indice.texcoord_index) < attrib.texcoords.size() / 2) {
                        const auto baseUV = 2 * static_cast<std::size_t>(indice.texcoord_index);
                        vertice.uv = glm::vec2(attrib.texcoords[baseUV],
                                              attrib.texcoords[baseUV + 1]);
                    } else {
                        uvCompletas = false;
                    }

                    necesitaNormal[j] = !(glm::dot(vertice.normal, vertice.normal) > 0.0f);
                }

                if (necesitaNormal[0] || necesitaNormal[1] || necesitaNormal[2]) {
                    const glm::vec3 normalCara = glm::cross(triangulo[1].posicion - triangulo[0].posicion,
                                                           triangulo[2].posicion - triangulo[0].posicion);
                    for (std::size_t j = 0; j < 3; ++j) {
                        if (necesitaNormal[j]) triangulo[j].normal = normalCara;
                    }
                }

                for (auto& vertice : triangulo) {
                    const float longitud2 = glm::dot(vertice.normal, vertice.normal);
                    if (longitud2 > 0.0f) vertice.normal = glm::normalize(vertice.normal);
                    verticesTotales.push_back(vertice);
                    indicesTotales.push_back(idx++);
                }
            }
        }

        coordenadasUVCompletas = uvCompletas && !verticesTotales.empty();
        crearBuffers(verticesTotales, indicesTotales);
    }

    Modelo::~Modelo() {
        if (idVBO != 0) glDeleteBuffers(1, &idVBO);
        if (idIBO != 0) glDeleteBuffers(1, &idIBO);
        if (idVAO != 0) glDeleteVertexArrays(1, &idVAO);
    }

    void Modelo::crearBuffers(const std::vector<Vertice>& vertices, const std::vector<GLuint>& indices) {
        numIndices = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &idVAO);
        glBindVertexArray(idVAO);

        glGenBuffers(1, &idVBO);
        glBindBuffer(GL_ARRAY_BUFFER, idVBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertice), vertices.data(), GL_STATIC_DRAW);

        glGenBuffers(1, &idIBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, idIBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

        // Atributo 0: Posición
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), (void*)offsetof(Vertice, posicion));
        glEnableVertexAttribArray(0);

        // Atributo 1: Normal
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertice), (void*)offsetof(Vertice, normal));
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertice),
                      reinterpret_cast<const void*>(offsetof(Vertice, uv)));
        glEnableVertexAttribArray(2);

        glBindVertexArray(0);
    }

    glm::mat4 Modelo::getMatrizModelado() const {
        glm::mat4 M = glm::mat4(1.0f);
        M = glm::translate(M, posicion);
        M = glm::rotate(M, glm::radians(rotacion.x), glm::vec3(1.0f, 0.0f, 0.0f));
        M = glm::rotate(M, glm::radians(rotacion.y), glm::vec3(0.0f, 1.0f, 0.0f));
        M = glm::rotate(M, glm::radians(rotacion.z), glm::vec3(0.0f, 0.0f, 1.0f));
        M = glm::scale(M, escala);
        return M;
    }

    void Modelo::dibujar(const ShaderProgram& shader) {
        if (idVAO != 0 && numIndices > 0) {
            shader.setUniformMat4("mModel", getMatrizModelado());
            glBindVertexArray(idVAO);
            glDrawElements(GL_TRIANGLES, numIndices, GL_UNSIGNED_INT, nullptr);
            glBindVertexArray(0);
        }
    }

}