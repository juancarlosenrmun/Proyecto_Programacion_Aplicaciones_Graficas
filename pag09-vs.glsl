#version 410 core

layout (location = 0) in vec3 posicion;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 uv;

uniform mat4 mModel;
uniform mat4 mVis;
uniform mat4 mProy;

out salidaVS {
    vec3 posicionV;
    vec3 normalV;
    vec2 uvV;
} salida;

void main() {
    mat4 mModelView = mVis * mModel;
    salida.posicionV = vec3(mModelView * vec4(posicion, 1.0));
    salida.normalV = transpose(inverse(mat3(mModelView))) * normal;
    salida.uvV = uv;

    gl_Position = mProy * vec4(salida.posicionV, 1.0);
}