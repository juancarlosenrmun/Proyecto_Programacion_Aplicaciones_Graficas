# Prácticas: Programación de Aplicaciones Gráficas (PAG)  
**Profesor:** Ángel Luis García Fernández  
**Alumno:** Juan Carlos Enríquez Muñoz  
**Año:** 2026

---
## Versión 2: Renderer

###  Resumen de Cambios Realizados

En esta práctica se ha extendido el motor gráfico desacoplando la interfaz de usuario de la lógica de renderizado mediante la integración de la biblioteca **Dear ImGui** y la implementación del patrón obsevador

#### 1. Integración de Dear ImGui
* **Selector de Color de Fondo (`COLOR DE FONDO`):** Se ha añadido una ventana interactiva para modificar el color de fondo a través de un selector de color triangular.
* **Consola de Eventos Interna (`CONSOLA`):** Se ha diseñado una ventan con área de desplazamiento, botón de limpiado y checkbox de *auto-scroll* para mostrar los mensajes por consola de la aplicación directamente en la interfaz.

#### 2. Arquitectura y Patrones de Diseño
* **Patrón Singleton:** Implementado en las clases `PAG::Renderer` y `PAG::GUI` para centralizar la gestión del motor gráfico y de la interfaz respectivamente.
* **Patrón Observador (Observer):**
    * **`PAG::Listener` (Interfaz/Abstracta):** Define el contrato `notificarCambioColor(r, g, b, a)` para los objetos interesados en reaccionar a cambios en la GUI.
    * **`PAG::GUI` (Sujeto/Publicador):** Gestiona la lista de observadores (`std::vector<Listener*>`). Al interactuar con la rueda de color, emite una notificación a los observadores sin tener dependencia directa de OpenGL o `PAG::Renderer`.
    * **`PAG::Renderer` (Observador Concreto):** Implementa `PAG::Listener` y se suscribe a `PAG::GUI` durante su método `inicializar()`. Al recibir la notificación, actualiza el estado de `glClearColor`.

#### 3. Refactorización del Bucle Principal (`main.cpp`)
* Se han eliminado todas las llamadas directas a funciones OpenGL de `main.cpp`.
* El ciclo de renderizado llama ordenadamente a `PAG::Renderer::getInstance().refrescar()` seguido de `PAG::GUI::getInstance().render()`.

---

## Versión 3: Primer Triángulo

En esta práctica se ha avanzado en el pipeline de renderizado desacoplando los archivos GLSL de C++ y añadiendo soporte para múltiples atributos por vértice (posición y color interpolado).

### 1. Carga Dinámica de Shaders GLSL desde Disco
* **Extracción a Archivos Externos:** El código GLSL se ha extraído a los archivos independientes `pag09-vs.glsl` (Vertex Shader) y `pag09-fs.glsl` (Fragment Shader).
* **Lectura Dinámica (`cargarArchivoTexto`):** Se implementó el método auxiliar privado en `PAG::Renderer` para leer el código fuente de los shaders en tiempo de ejecución utilizando `std::ifstream` y `std::stringstream`.
* **Verificación de Errores (`comprobarComprobacionShader` y `comprobarEnlazadoProgram`):** Se agregaron métodos de control que consultan la bitácora de OpenGL (`glGetShaderInfoLog` y `glGetProgramInfoLog`) y lanzan excepciones `std::runtime_error` en caso de fallos de compilación o enlazado.

### 2. Paso de Atributos e Interpolación de Colores
* **Atributo 0 (Posición):** Declarado en el Vertex Shader mediante `layout (location = 0) in vec3 posicion`.
* **Atributo 1 (Color):** Declarado en el Vertex Shader mediante `layout (location = 1) in vec3 color`.
* **Interpolación en Fragment Shader:** El Vertex Shader envía el color al Fragment Shader mediante una variable de salida (`out vec3 vColor`), permitiendo que el rasterizador interpole los colores a lo largo de la superficie del triángulo creando un gradiente.

### 3. Organización de VBOs (Entrelazados vs No Entrelazados)
Se implementaron dos estrategias para la gestión de buffers de vértices en `PAG::Renderer`:
* **VBOs No Entrelazados (`crearModeloNoEntrelazado`):** Utiliza dos buffers independientes (`idVBO` para posiciones e `idVBO_color` para colores).
* **VBO Entrelazado (`crearModeloEntrelazado`):** Utiliza una estructura C++ (`struct Vertice`) contigua en memoria y un único buffer (`idVBO`), haciendo uso de `sizeof(Vertice)` como *stride* y `offsetof` para calcular el desplazamiento (*offset*) de cada atributo.

---
## Versión 04: Gestionando Shader Programs

En esta práctica se ha completado el desacoplamiento de la compilación y enlazado de shaders fuera de `PAG::Renderer`, encapsulándolo en una clase dedicada y añadiendo control de carga interactiva desde la interfaz de usuario.

### 1. Encapsulamiento en la Clase `PAG::ShaderProgram`
* **Principio de Responsabilidad Única (SRP):** Se extrajo de `PAG::Renderer` toda la lógica asociada al ciclo de vida de los shaders (creación, lectura de ficheros `.glsl`, compilación de Vertex/Fragment Shader, enlazado del programa, liberación de recursos y activación con `glUseProgram`).
* **Seguridad de Memoria de Vídeo:** `ShaderProgram` administra internamente los identificadores de la GPU (`idVS`, `idFS`, `idSP`), ofreciendo el método `estaListo()` para que `Renderer` verifique la validez del estado antes de emitir órdenes de renderizado.
* **Manejo de Excepciones:** Ante cualquier fallo de apertura de archivo, compilación o enlazado, `ShaderProgram` captura el log técnico de OpenGL y lanza una excepción `std::runtime_error` que es enviada a la **CONSOLA** de ImGui.

### 2. Interfaz Interactiva en Dear ImGui (`Shader Program`)
* **Control de Entrada de Texto (`ImGui::InputText`):** Integración del módulo `imgui_stdlib.h` para vincular directamente objetos `std::string` (`nombreShaderBase`) al campo de texto de la interfaz con la marca `ImGuiInputTextFlags_AutoSelectAll`.
* **Botón de Carga (`ImGui::Button`):** Se incorporó la ventana interactiva `"Shader Program"` con el botón **Load**, permitiendo al usuario ingresar la parte común del nombre del shader (ej. `../pag04`) para cargarlo en tiempo de ejecución.

### 3. Extensión del Patrón Observador
* **Actualización de `PAG::Listener`:** Se añadió el método virtual `notificarCargarShader(const std::string& nombreBase)` a la interfaz del observador.
* **Flujo de Notificación:** Cuando el usuario pulsa el botón **Load** en la GUI, esta notifica a los observadores registrados. `PAG::Renderer` recibe el evento en `notificarCargarShader` y delega la lectura e instalación del nuevo shader en su atributo `shaderProgram`.

---

## Versión 05: La Cámara Virtual

En esta versión  se ha añadido soporte completo para una cámara virtual 3D utilizando la biblioteca **GLM** (*OpenGL Mathematics*).

### 1. Clase `PAG::Camara`
* **Definición Teórica:** Implementa los parámetros de visión ($eye$, $lookAt$, $up$) y la proyección de la cámara ($fovY$, $aspecto$, $zNear$, $zFar$).
* **Cálculo de Matrices:**
  * **Matriz de Visión ($V$):** Generada mediante `glm::lookAt`.
  * **Matriz de Proyección ($P$):** Generada mediante `glm::perspective`.
* **Movimientos Soportados:**
  * **Pan:** Rotación horizontal del vector de visión alrededor del eje vertical local $v$.
  * **Tilt:** Rotación vertical del vector de visión alrededor del eje horizontal local $u$.
  * **Dolly:** Traslación en el plano horizontal $XZ$ local.
  * **Crane:** Traslación vertical en el eje $Y$.
  * **Orbit:** Rotación en latitud y longitud alrededor del punto de interés $lookAt$.
  * **Zoom:** Modificación interactiva del ángulo $fovY$.

### 2. Envío de Uniforms al Vertex Shader
* Se extendió la clase `PAG::ShaderProgram` con el método `setUniformMat4`.
* Durante el ciclo de refresco (`refrescar()`), `PAG::Renderer` envía las matrices `mVis` y `mProy` al Vertex Shader `pag05-vs.glsl`.

### 3. Controles Interactivos e Interacción con el Ratón
* **Ventana ImGui (`Camera`):** Selector combo para elegir el tipo de movimiento activo y botones/sliders de control.
* **Arrastre del Ratón:** Mediante `cursor_position_callback` en GLFW, al hacer clic izquierdo y arrastrar el ratón fuera de los paneles de ImGui, se aplica el movimiento activo a la cámara.

---

## Versión 06: Modelos

En esta práctica se desacopla la gestión geométrica del renderizador (`PAG::Renderer`), introduciendo la clase `PAG::Modelo` para importar archivos OBJ e instanciar múltiples modelos en la escena.

### 1. Integración de Assimp
* Se utiliza la librería **Assimp** (*Open Asset Import Library*) mediante los flags `aiProcess_JoinIdenticalVertices`, `aiProcess_Triangulate` y `aiProcess_GenSmoothNormals`.
* Se recorren todas las mallas del archivo para consolidar vértices e índices en un único Vertex Array Object (VAO) por cada modelo.

### 2. Transformaciones de Modelado (Matriz M)
* Cada modelo administra sus vectores de **Posición**, **Rotación** y **Escala**.
* La matriz $M$ es enviada a la GPU como un uniform (`mModel`) antes del renderizado de cada objeto.
* El Vertex Shader (`pag06-vs.glsl`) procesa la posición final mediante:
  $$gl\_Position = mProy \cdot mVis \cdot mModel \cdot vec4(posicion, 1.0)$$

### 3. Controles en la Interfaz (Dear ImGui)
* **Gestor de Modelos:** Permite cargar archivos OBJ especificando la ruta relativa o mediante un selector.
* **Transformación interactiva:** Sliders de edición continua para mover, rotar y escalar el modelo seleccionado en tiempo real.
* **Modo Alambre:** Permite alternar la visualización entre `GL_LINE` y `GL_FILL`.

## Versión 07: Subrutinas GLSL y Materiales

En esta versión se ha añadido soporte para las propiedades de materiales ópticos de los objetos 3D y se ha implementado el uso de subrutinas GLSL para alternar modos de visualización sin introducir estructuras de control condicionales (`if`) en la GPU.

### 1. Gestión de Materiales en la Clase `PAG::Modelo`
- **Estructura `Material`:** Se encapsulan las propiedades ópticas del objeto: color ambiente ($K_a$), color difuso ($K_d$), color especular ($K_s$) y exponente de brillo especular (`shininess`).
- **Asociación por Modelo:** Cada instancia de `PAG::Modelo` gestiona sus propias propiedades de material a través de los métodos `getMaterial()` y `setMaterial()`.
- **Integración con ImGui:** Se han incorporado editores de color (`ImGui::ColorEdit3`) y deslizadores numéricos (`ImGui::SliderFloat`) dentro del panel *Gestor de Modelos* para consultar y modificar el material del objeto seleccionado en tiempo real.

### 2. Bloques de Interfaz GLSL (`interface blocks`)
- **Agrupación de Datos en Pipeline:** Se han sustituido las variables sueltas `in`/`out` por un bloque de interfaz denominado `salidaVS` en el Vertex Shader y recibido como `entrada` en el Fragment Shader (`pag07-vs.glsl` / `pag07-fs.glsl`).
- **Estructuración:** Facilita la transferencia limpia de la posición en espacio de cámara y la matriz normal calculada sin riesgo de colisión de nombres.

### 3. Subrutinas GLSL (Renderizado sin condicionales)
- **Definición en Shader:** Se ha declarado el tipo de subrutina `subroutine vec4 fCalcularColor()` junto a su uniform `uMetodoColorElegido` en el Fragment Shader.
- **Implementaciones Concretas:**
  - `colorAlambre()`: Devuelve un color rojo constante (`vec4(1.0, 0.0, 0.0, 1.0)`) para dibujar las aristas en modo alambre (`GL_LINE`).
  - `colorSolido()`: Utiliza el componente difuso ($K_d$) del material para pintar la superficie en modo sólido (`GL_FILL`).
- **Activación desde C++:** En `PAG::Renderer::refrescar()`, tras invocar `glUseProgram`, se consulta el identificador de la subrutina activa mediante `glGetSubroutineIndex` y se aplica a la GPU utilizando `glUniformSubroutinesuiv`.

### 4. Extensión de `PAG::ShaderProgram` y GUI
- **Nuevos Métodos Uniform:** Se añadieron los métodos `setUniformVec3` y `setUniformFloat` a la clase `PAG::ShaderProgram` para transmitir las propiedades del material al shader en cada fotograma.
- **Estado Inicial Plegado:** Se ha configurado la opción `ImGuiCond_Once` con `ImGui::SetNextWindowCollapsed(true)` en los paneles de ImGui para arrancar la aplicación con las ventanas recogidas y mantener despejada la vista principal 3D.

## Versión 08: Iluminación y sombreado

En esta versión se ha añadido soporte para cuatro tipos de fuentes luminosas y se ha modificado el renderizado para acumular la contribución de cada luz activa.

### 1. Gestión de Luces con el Patrón Estrategia
- **Clase `PAG::Luz`:** Almacena el tipo de fuente y sus propiedades mediante `TipoLuz` y `PropiedadesLuz`.
- **Aplicadores de luz:** `AplicadorLuzAmbiente`, `AplicadorLuzPuntual`, `AplicadorLuzDireccional` y `AplicadorLuzFoco` seleccionan la subrutina correspondiente y envían al shader las intensidades, posiciones y direcciones de la fuente.
- **Espacio de visión:** Las posiciones se transforman con la matriz de visión y las direcciones con su parte lineal, de modo que los datos de las luces y de los fragmentos están en el mismo espacio.

### 2. Normales y Modelo de Iluminación
- **Atributos del vértice:** El `Modelo` almacena la posición y la normal de cada vértice en el VBO. Si el OBJ no proporciona normales para una cara, se calcula su normal geométrica.
- **Reflexión difusa y especular:** El Fragment Shader calcula la componente difusa mediante el modelo de Lambert y la especular mediante el modelo de Phong, utilizando las propiedades del material (`Ka`, `Kd`, `Ks` y `shininess`).
- **Tipos de fuente:** Se implementan subrutinas GLSL para la luz ambiente, la puntual, la direccional y el foco. Este último limita la iluminación al cono definido por su dirección y ángulo de apertura.

### 3. Renderizado Multipasada
- **Una pasada por luz:** `PAG::Renderer::refrescar()` recorre las luces activas y dibuja la escena con la subrutina y los parámetros de cada fuente.
- **Mezcla de contribuciones:** La primera pasada escribe el color y la profundidad. Las siguientes suman su iluminación mediante `glBlendFunc(GL_SRC_ALPHA, GL_ONE)` y reutilizan la profundidad con las escrituras del búfer Z desactivadas.
- **Modos de visualización:** El modo alambre conserva la subrutina `colorAlambre()`. Si no hay luces activas, se mantiene la visualización sólida con `colorSolido()`.

### 4. Control de Luces en Dear ImGui
- **Panel `Luces`:** Permite crear, seleccionar, activar y eliminar fuentes luminosas, así como cambiar su tipo.
- **Edición de propiedades:** Los controles muestran las propiedades correspondientes al tipo seleccionado, incluidos el color ambiente, las intensidades difusa y especular, la posición, la dirección y los parámetros del foco.
- **Carga de shaders:** Para utilizar las subrutinas de iluminación, se carga el par de shaders de esta práctica mediante el control **Shader Program**. El nombre base depende de los archivos GLSL incluidos en el proyecto.

---

## Versión 09: Texturas

En esta versión se incorpora la aplicación de imágenes PNG a los modelos 3D mediante coordenadas de textura, manteniendo los modos de visualización y la iluminación de la escena. La implementación de esta versión se encuentra en la rama `DEV`.

### 1. Carga y Gestión de Texturas
- **Clase `PAG::Textura`:** Carga imágenes PNG con **LodePNG**, comprueba el tamaño máximo admitido por OpenGL y voltea las filas de la imagen antes de subirla a la GPU.
- **Configuración de OpenGL:** La textura se almacena en formato RGBA, utiliza repetición en ambos ejes y filtrado lineal con mipmaps. El destructor libera el identificador de OpenGL y se deshabilitan las copias para evitar liberaciones duplicadas.
- **Asociación al Modelo:** Cada `PAG::Modelo` puede almacenar una textura mediante `std::unique_ptr`; al sustituirla o quitarla se liberan sus recursos.

### 2. Coordenadas UV y Shaders
- **Carga de OBJ:** Se leen las coordenadas de textura con **tinyobjloader** y se añaden al `Vertice` como `uv`. El atributo 2 del VAO transmite estas coordenadas al Vertex Shader.
- **Validación:** El modelo registra si todos sus vértices tienen coordenadas UV válidas. La carga de una textura solo se permite para modelos con coordenadas completas.
- **Shaders `pag09`:** El Vertex Shader pasa las coordenadas al Fragment Shader, que utiliza `uTextura` y `uUsarTextura` para seleccionar el color de la imagen o el color del material. La textura interviene en las componentes ambiente y difusa; la componente especular sigue utilizando el material.

### 3. Renderizado y Controles en Dear ImGui
- **Modos de visualización:** El panel **Gestor de Modelos** permite seleccionar **Alambre**, **Solido** o **Textura**. En modo textura, los modelos sin imagen asignada conservan el color de su material.
- **Carga y retirada:** Para el modelo seleccionado se puede introducir una ruta PNG y utilizar los botones **Cargar textura** y **Quitar textura**. Los errores de carga se muestran en la consola de la interfaz.
- **Patrón Observador:** `PAG::Listener` incorpora notificaciones para cambiar el modo de visualización y cargar o quitar una textura; `PAG::Renderer` gestiona estas operaciones y activa la textura de cada modelo durante el dibujado.
- **Uso:** Se debe cargar el par de shaders de la práctica mediante **Shader Program**, indicando la ruta base correspondiente a `pag09`, y seleccionar el modo **Textura**.

---

## Diagrama de Clases UML (Actualizado)

```mermaid

classDiagram
  Listener <|.. Renderer
  GUI --> Listener : notifica
  GUI ..> Renderer : consulta la escena
  Renderer *-- Camara
  Renderer *-- ShaderProgram
  Renderer *-- "0..*" Modelo
  Renderer *-- "0..*" Luz
  Modelo *-- Material
  Modelo *-- "0..1" Textura
  Modelo ..> Vertice : prepara el VBO
  Luz *-- PropiedadesLuz
  Luz --> TipoLuz
  Luz ..> AplicadorLuz : selecciona
  AplicadorLuz ..> ShaderProgram : configura
  AplicadorLuz <|-- AplicadorLuzAmbiente
  AplicadorLuz <|-- AplicadorLuzPuntual
  AplicadorLuz <|-- AplicadorLuzDireccional
  AplicadorLuz <|-- AplicadorLuzFoco

  class Listener {
    <<interface>>
    +notificarAnadirLuz(tipo)
    +notificarEditarLuz(indice, tipo, propiedades)
    +notificarEliminarLuz(indice)
    +notificarCambiarModoVisualizacion(modo)
    +notificarCargarTextura(indice, ruta)
    +notificarQuitarTextura(indice)
  }
  class Renderer {
    +refrescar()
    +getLuces()
    -dibujarModelos()
  }
  class GUI {
    +render()
    -ventanaLuces()
  }
  class Luz {
    -TipoLuz tipo
    -PropiedadesLuz propiedades
    +aplicar(mVis, sp)
  }
  class TipoLuz {
    <<enumeration>>
    AMBIENTE
    PUNTUAL
    DIRECCIONAL
    FOCO
  }
  class AplicadorLuz {
    <<abstract>>
    +aplicarLuz(propiedades, mVis, sp)
  }
  class ShaderProgram {
    +activar()
    +seleccionarSubrutinaFragmento(nombre)
  }
  class Textura {
    -GLuint id
    +activar(unidad)
  }
  class PropiedadesLuz {
    +bool activa
    +vec3 Ia
    +vec3 Id
    +vec3 Is
    +vec3 p
    +vec3 d
    +float gamma
    +float s
  }
```
