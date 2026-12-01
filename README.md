<div align="center">

```ocaml
NUNCA OMITIR / IGNORAR / EVITAR LEERME
```

</div>

<h1 align="center">
  <br>
  plus2
  <br>
</h1>

<h4 align="center">Plus2 es una colección de bibliotecas minimalistas, compuestas por un único archivo de cabecera, que implementan funcionalidades básicas.</h4>

<p align="center"><strong>Versión preparada: 1.0.0</strong> · La publicación oficial de la etiqueta y la release está pendiente.</p>

<p align="center">
  <a href="https://cppreference.com/cpp/17">
    <img src="https://img.shields.io/badge/cpp-17-blue"
         alt="cpp">
  </a>
  <a href="https://www.jetbrains.com/es-es/clion/">
    <img src="https://img.shields.io/badge/Clion-2026-blue">
  </a>
</p>

<pre align="center">
  <a href="#configuracion">CONFIGURACION</a> • <a href="#dependencias">DEPENDENCIAS</a> • <a href="#descargar">DESCARGAR</a> • <a href="#colaboradores">COLABORADORES</a> • <a href="#licencia">LICENCIA</a>
</pre>

<p align="center">
  <sup>
      <sup>
            Español,
            <strike>Ingles</strike>,
            <strike>Chino (中文)</strike>
      </sup>
  </sup>
</p>

## :octocat: ‎ <sup><sub><samp>¡HOLA! ¡GRACIAS POR VENIR!</samp></sub></sup>
     
Plus2 es una colección de bibliotecas minimalistas, compuestas por un único archivo de cabecera, que implementan funcionalidades básicas. Las cabeceras pueden incluirse individualmente y declaran sus dependencias directas. Por ejemplo, `p2ruta.h` incluye `p2string.h` para trabajar con `p2::string` y `p2::stringview`. Las implementaciones que lo requieren se activan definiendo `P2_IMPL` en una única unidad de traducción.

## 📦 Características

## `plus2/p2string.h` — Cadenas de texto

Proporciona `p2::string`, un contenedor dinámico de texto terminado en nulo. Administra su propia memoria, permite modificar el contenido y ofrece operaciones habituales sin depender de `std::string`.

También incluye:

- Búsqueda de caracteres y subcadenas, comprobación de prefijos y sufijos.
- Extracción de subcadenas, inserción, eliminación y reemplazo.
- División por separadores y separación de argumentos de línea de comandos mediante `p2::stringsplit`.
- Formato de texto con `setf`, `appendf` y `p2::strprintf`.
- Recorte de espacios, conversión de mayúsculas/minúsculas y conversión a tipos numéricos.
- `p2::stringview`, una vista no propietaria sobre un tramo de texto existente.
- Conversión UTF-8 / UTF-16 en Windows mediante `p2::str_to_wide` y `p2::str_to_utf8`.

### Ejemplo

```cpp
#include <cstdio>
#include <p2string.h>

int main()
{
	p2::string mensaje = "Hola, ";
	mensaje += "Plus2";

	p2::string resultado = mensaje.replace("Plus2", "mundo");
	std::printf("%s\n", resultado.c_str());

	return 0;
}
```

Para compilar la implementación en un único archivo `.cpp`, define `P2_IMPL` antes de incluir la cabecera en ese archivo. No definas la macro en más de una unidad de traducción:

```cpp
#define P2_IMPL
#include <p2string.h>
```

`p2::string` trabaja con bytes `char`; sus operaciones no interpretan grafemas ni posiciones Unicode. Para texto UTF-8, los índices y longitudes representan bytes. Los índices devueltos por `indexof` y `lastindexof` son `int`; si una coincidencia supera `INT_MAX`, se lanza `std::overflow_error`. Los índices negativos de `substr` se cuentan desde el final; los que quedan fuera del rango devuelven una cadena vacía. `as_int()` satura los valores que exceden el rango de `int`; `as_uint()` conserva la conversión modular a 32 bits en todas las plataformas.

`stringview` no posee el texto: el almacenamiento original debe seguir vivo y no moverse ni realojarse mientras se use la vista. Un tramo de vista no tiene por qué terminar en nulo; utiliza `data()` junto con `len()` o conviértelo a `p2::string` antes de pasarlo a una API que requiera una cadena terminada en nulo. `c_str()` devuelve el puntero inicial, pero no añade un terminador al final del tramo.


## `plus2/p2lista.h` — Listas dinámicas

Proporciona `p2::lista<T>`, un contenedor dinámico genérico para almacenar elementos de cualquier tipo. Construye y destruye los objetos individualmente, por lo que admite tipos con constructores y destructores propios.

Incluye:

- Inserción al final o en una posición concreta, y eliminación por índice.
- Acceso por índice, búsqueda y comprobación de pertenencia.
- Copia, movimiento e inicialización mediante listas de valores.
- Iteradores compatibles con bucles basados en rango.
- Operaciones de pila mediante `push`, `pop` y `top`.
- Búsqueda condicional con `any`, ordenación con comparador y acceso al bloque contiguo mediante `data`.

Es una cabecera de plantillas: su implementación está íntegramente en el propio archivo y no requiere `P2_IMPL`.

### Ejemplo

```cpp
#include <cstdio>
#include <p2lista.h>

int main()
{
	p2::lista<int> valores = { 10, 20, 30 };
	valores.add(40);
	valores.insert(1, 15);
	valores.remove(2);

	for (int valor : valores)
		std::printf("%d\n", valor);

	return 0;
}
```

La lista administra la vida de sus elementos. Las referencias, punteros e iteradores pueden invalidarse al ampliar la capacidad, insertar o eliminar elementos. `insert(indice)` devuelve una referencia al elemento creado y lanza `std::out_of_range` si el índice no es válido; las sobrecargas que reciben un valor ignoran índices no válidos. `indexof` devuelve `-1` cuando no encuentra el elemento y lanza `std::overflow_error` si la posición encontrada no cabe en `int`.


## `plus2/p2dicc.h` — Diccionarios

Proporciona `p2::dicc<TKey, TValue>`, un contenedor de pares clave/valor que mantiene el orden de inserción y permite buscar tanto por clave como por valor.

Incluye:

- Acceso mediante `operator[]`: crea una entrada si la clave no existe; en un diccionario constante, una clave desconocida genera una excepción.
- Inserción explícita con `add` y actualización o inserción con `set`.
- Búsqueda con `index_of`, `contains_key` y `contains_value`.
- Acceso a los pares mediante `get_pair`, `get_pair_at` e iteradores.
- Eliminación por clave o índice, copia, movimiento y listas de inicialización.
- Ordenación mediante un comparador proporcionado por el usuario.

Las claves duplicadas se rechazan por defecto. Se puede desactivar esta comprobación antes de incluir la cabecera definiendo `P2_DICC_CHECK_FOR_DUPLICATE_KEYS` como `0`. La reserva de memoria se realiza en bloques configurables mediante `P2_DICC_ALLOC_STEP`.

### Ejemplo

```cpp
#include <cstdio>
#include <p2dicc.h>

int main()
{
	p2::dicc<int, int> puntuaciones;
	puntuaciones[10] = 100;
	puntuaciones[20] = 200;
	puntuaciones.set(30, 300);

	for (const auto& par : puntuaciones)
		std::printf("%d: %d\n", par.key(), par.value());

	return 0;
}
```

`p2::dicc` administra la vida de las claves y los valores. La clave de cada par es de solo lectura y los pares no admiten asignación completa, para impedir que se cambie una clave ya insertada; el valor sí puede modificarse mediante `value()`. Sus búsquedas son lineales. `index_of` devuelve `-1` cuando no encuentra la clave y lanza `std::overflow_error` si la posición no cabe en `int`. La eliminación conserva el bloque de memoria cuando las asignaciones move de clave y valor no lanzan excepciones; en otros casos reconstruye el almacenamiento. `sort` recibe un comparador que opera sobre pares constantes y crea un bloque ordenado nuevo, por lo que invalida punteros, referencias e iteradores anteriores.


## `plus2/p2ref.h` — Referencias compartidas

Proporciona `p2::ref<T>`, un puntero compartido que administra automáticamente la vida del objeto. Cada copia incrementa un contador y el objeto se destruye cuando se libera la última referencia.

Incluye:

- Construcción desde un puntero y asignación desde otro `ref`.
- Copia y movimiento.
- Acceso mediante `ptr`, `get`, `operator->` y `operator*`.
- Consulta de referencias con `count`, `use_count` y `unique`.
- Liberación y sustitución del objeto mediante `reset`.
- Contador atómico para coordinar copias y liberaciones desde distintos hilos.

### Ejemplo

```cpp
#include <cstdio>
#include <p2ref.h>

struct Objeto
{
	int valor = 42;
};

int main()
{
	p2::ref<Objeto> primero = new Objeto;
	p2::ref<Objeto> segundo = primero;

	std::printf("Valor: %d\n", segundo->valor);
	std::printf("Referencias: %d\n", primero.count());

	return 0;
}
```

El contador de referencias es atómico, pero eso no convierte automáticamente en segura la modificación concurrente del objeto apuntado. Las copias y liberaciones desde instancias `ref` distintas pueden compartir el contador entre hilos; modificar concurrentemente la misma instancia `ref` sigue requiriendo sincronización externa. El objeto se destruye mediante `delete`, por lo que el puntero debe ser compatible con esa forma de liberación. La construcción y asignación desde un puntero transfieren su propiedad a `ref`: no entregues el mismo puntero sin procesar a más de un control de referencias. `count()` devuelve un `int` saturado en `INT_MAX`, mientras que `use_count()` conserva el recuento en `size_t`.


## `plus2/p2func.h` — Contenedores de funciones

Proporciona `p2::func<Firma>`, un contenedor de función con borrado de tipo que permite almacenar punteros a funciones, lambdas y otros objetos invocables, incluidos los que mantienen capturas.

Incluye:

- Almacenamiento de funciones con firma conocida, por ejemplo `p2::func<int(int)>`.
- Captura de variables mediante lambdas.
- Copia independiente del objeto invocable, movimiento y asignación.
- Comparación con `nullptr` para comprobar si contiene una función.
- Liberación automática del objeto invocable almacenado.

Al invocar un contenedor vacío de retorno `void`, no se ejecuta ninguna acción. Si el retorno es un tipo construible por defecto, devuelve un valor inicializado; en caso contrario, lanza `std::bad_function_call`.

### Ejemplo

```cpp
#include <cstdio>
#include <p2func.h>

int main()
{
	int numero = 0;
	p2::func<void()> accion = [&numero]() {
		numero += 10;
	};

	accion();
	std::printf("Resultado: %d\n", numero);

	return 0;
}
```

Los objetos invocables almacenados deben ser copiables, ya que `p2::func` permite clonar el contenido al copiar el contenedor. La copia de un lambda copia sus capturas según las reglas normales de C++. Los punteros a funciones, métodos o datos miembro nulos y los `std::function` vacíos se interpretan como contenedores vacíos. Al asignar un nuevo callable, se construye antes de liberar el anterior, de modo que una excepción durante su copia conserva el contenido previo.


## `plus2/p2archivo.h` — Archivos

Proporciona `p2::archivo`, una clase para leer y escribir archivos binarios y de texto mediante la biblioteca estándar de C.

Incluye:

- Apertura en modo lectura, escritura o agregado.
- Lectura y escritura de bloques de bytes y tipos triviales.
- Consulta del tamaño, posición, modo y fin del archivo.
- Lectura de líneas y del contenido restante.
- Escritura de líneas con saltos configurables `CR`, `LF` o `CRLF`.
- Escritura con formato mediante `writeformat`.
- Consulta de existencia y tamaño mediante `archivo_existe` y `tamano_archivo`.
- Excepciones con código de error y mensaje.

La implementación se encuentra en la cabecera y se activa con `P2_IMPL`. Define la macro en una sola unidad de traducción.

### Ejemplo

```cpp
#include <p2archivo.h>

int main()
{
	p2::archivo archivo("datos.bin");
	archivo.open(p2::modo_archivo::escritura);

	const unsigned int dato = 42;
	archivo.write(dato);
	archivo.close();

	return 0;
}
```

La lectura y escritura de tipos se realiza en formato binario nativo y solo admite tipos trivialmente copiables. La lectura tipada primero recibe el bloque completo en un temporal y solo modifica el destino si la lectura tiene éxito; una lectura incompleta deja el valor original intacto. `readtoend` devuelve `nullptr` y establece el tamaño de salida a cero cuando el archivo está cerrado. Las posiciones usan funciones de 64 bits en Windows y POSIX, y se prueban archivos dispersos con offsets superiores a 2 GiB. No proporciona serialización portable entre arquitecturas, compiladores o formatos distintos. `writeformat` también actualiza la posición con las funciones de 64 bits. `tamano_archivo` devuelve `0` cuando la consulta falla y lanza `excepcion_archivo` si el tamaño no cabe en `size_t`. Los punteros devueltos por `readline` y `readtoend` pertenecen al búfer interno y quedan invalidados al ejecutar de nuevo cualquiera de esas dos lecturas. Una apertura con un modo inválido lanza una excepción sin cerrar el archivo que ya estuviera abierto.


## `plus2/p2buffer.h` — Buffers circulares

Proporciona `p2::buffer_circular`, un buffer de bytes con almacenamiento circular. Permite insertar y consumir datos sin desplazar el contenido restante, y divide las operaciones en uno o dos tramos cuando el bloque cruza el final de la memoria reservada.

Incluye:

- Inserción y extracción de bytes o bloques completos.
- Consulta de capacidad, ocupación y posiciones de lectura/escritura.
- Ampliación de capacidad conservando los datos.
- Acceso directo a los tramos disponibles mediante `push_map`, `peek_map` y `take_map`.
- Adaptador `p2::buffer_circular_tipado<T>` para almacenar tipos trivialmente copiables.

### Ejemplo

```cpp
#include <cstdint>
#include <p2buffer.h>

int main()
{
	p2::buffer_circular buffer(8);
	const uint8_t datos[] = { 10, 20, 30, 40 };

	buffer.push(datos, 4);

	uint8_t primero = buffer.take();
	return primero == 10 ? 0 : 1;
}
```

`push_map` reserva espacio y avanza la cabeza del buffer antes de que el llamador escriba en los tramos devueltos. Es necesario escribir todos los bytes reservados. Para consultar datos sin consumirlos, utiliza `peek_map`; para obtenerlos y consumirlos, utiliza `take_map`. `set_capacity` realoja el almacenamiento e invalida todos los mapas y punteros obtenidos anteriormente. `mapeo_buffer::write_from` y `read_to` requieren que los tramos de origen y destino no se solapen con la memoria mapeada. `ensure_capacity_for_push` reserva capacidad suficiente, pero no inserta los datos; la inserción se realiza después con `push`. Un buffer movido conserva un estado vacío válido: los mapas de tamaño cero no realizan aritmética sobre punteros nulos y puede volver a reservarse capacidad.


## `plus2/p2tablahash.h` — Tablas hash

Proporciona `p2::tabla_hash<TKey, TValue>`, un contenedor asociativo que calcula un hash para cada clave y mantiene sus entradas ordenadas por ese valor. Las búsquedas utilizan búsqueda binaria y recorren las entradas con el mismo hash para resolver colisiones comparando las claves.

Incluye:

- Inserción y actualización mediante `add`, `add_unsorted` y `set`.
- Acceso mediante `operator[]`, búsqueda con `index_of` y consulta con `contains` o `get`.
- Eliminación por clave o índice, acceso por posición e iteradores.
- Ordenación de entradas insertadas sin ordenar.
- Hashes predeterminados para cadenas C, enteros, booleanos, `float` y `double`.
- Compatibilidad con funciones hash personalizadas.

La implementación de los hashes predeterminados se activa con `P2_IMPL`, definida en una sola unidad de traducción. La tabla y sus operaciones de plantilla están disponibles al incluir la cabecera.

### Ejemplo

```cpp
#include <cstdio>
#include <p2tablahash.h>

int main()
{
	p2::tabla_hash<int, const char*> nombres;
	nombres[10] = "Asteria";
	nombres[20] = "Cid";

	std::printf("%s\n", nombres[10]);
	return 0;
}
```

Las claves y sus hashes son de solo lectura después de insertarse; la asignación completa de una entrada está deshabilitada para impedir que se alteren accidentalmente. El valor asociado sí puede modificarse mediante `value()`. Las claves se comparan además de comparar sus hashes, por lo que distintas claves con el mismo hash pueden coexistir. Los tipos personalizados deben proporcionar un `THasher` con un método estático `hash(clave)` y una operación de igualdad entre claves.

Las claves `const char*` se comparan por contenido, pero la tabla no copia ni posee la memoria apuntada: la cadena debe seguir viva y no cambiar mientras permanezca como clave. Para insertar entradas sin ordenar se puede usar `add_unsorted` o `add(..., false)`; estas operaciones no comprueban duplicados y las búsquedas se realizan linealmente hasta llamar a `sort()`. La ordenación y las inserciones en medio reconstruyen el almacenamiento, por lo que invalidan referencias, punteros e iteradores anteriores. La eliminación conserva el bloque cuando las asignaciones move de clave y valor no pueden lanzar excepciones. Las operaciones de inserción preparan la nueva entrada antes de ordenar o ampliar el almacenamiento, por lo que admiten claves y valores referenciados desde otras entradas de la misma tabla.


## `plus2/p2conj.h` — Conjuntos

Proporciona `p2::conj<T>`, un conjunto de valores únicos que mantiene sus elementos ordenados por hash. Utiliza búsqueda binaria y compara los valores dentro de cada rango de hash para resolver colisiones.

Incluye:

- Inserción ordenada mediante `add` y sin ordenar mediante `add_unsorted`.
- Comprobación de pertenencia con `contains` y búsqueda de posición con `index_of`.
- Eliminación por valor o índice y acceso mediante `at`.
- Ordenación de elementos insertados sin ordenar.
- Iteradores, copia, movimiento y limpieza del conjunto.
- Hashes predeterminados para cadenas C, enteros, booleanos, `float` y `double`.
- Compatibilidad con funciones hash personalizadas.

La implementación de los hashes predeterminados se activa con `P2_IMPL`, definida en una sola unidad de traducción. La clase también está disponible con el alias `p2::conjunto<T>`.

### Ejemplo

```cpp
#include <cstdio>
#include <p2conj.h>

int main()
{
	p2::conj<int> valores;
	valores.add(10);
	valores.add(20);

	if (valores.contains(10))
		std::printf("El conjunto contiene 10\n");

	return 0;
}
```

Los valores y sus hashes son de solo lectura una vez insertados, y la asignación completa de una entrada está deshabilitada para impedir que se sustituya su identidad. Valores distintos con el mismo hash pueden coexistir. Los tipos personalizados deben proporcionar un `THasher` con un método estático `hash(valor)` y una operación de igualdad entre valores.

Las claves `const char*` se comparan por contenido, pero el conjunto no copia ni posee la memoria apuntada: la cadena debe seguir viva y no cambiar mientras sea un elemento. `add_unsorted` evita la comprobación de duplicados y permite insertar valores repetidos; las búsquedas serán lineales hasta llamar a `sort()`. La ordenación y las inserciones en medio reconstruyen el almacenamiento, por lo que invalidan referencias, punteros e iteradores anteriores. La eliminación conserva el bloque cuando el tipo permite asignación move sin excepciones. La inserción prepara el nuevo elemento antes de ordenar o ampliar el vector, por lo que puede recibir como argumento un valor referenciado desde una entrada del mismo conjunto.


## `plus2/p2ruta.h` — Manipulación de rutas

Proporciona utilidades en `p2::ruta` para consultar, comparar y combinar rutas de archivos y directorios. Acepta tanto separadores `/` como `\\`, y trabaja con `p2::stringview` para evitar copias innecesarias en los argumentos.

Incluye:

- Obtención, comprobación, cambio y eliminación de extensiones.
- Unión de dos rutas mediante `unir`.
- Comparación sensible o insensible a mayúsculas y minúsculas, tratando las barras como equivalentes.
- Obtención del directorio contenedor, del nombre de archivo y del nombre sin extensión.

### Ejemplo

```cpp
#include <cstdio>
#include <p2ruta.h>

int main()
{
	p2::string nombre = p2::ruta::obtener_nombre_archivo("datos/personaje.bin");
	p2::string ruta = p2::ruta::cambiar_extension("datos/personaje.bin", "json");

	std::printf("Archivo: %s\n", nombre.c_str());
	std::printf("Nueva ruta: %s\n", ruta.c_str());
	return 0;
}
```

Las funciones no acceden al sistema de archivos ni comprueban si las rutas existen. Solo manipulan sus componentes como texto. Los nombres que empiezan por un punto, como `.config`, no se consideran una extensión; en `.config.local`, la extensión es `.local`. Los segmentos especiales `.` y `..` tampoco se interpretan como extensiones.

`unir` concatena los componentes: añade `/` cuando la primera ruta no termina en separador y elimina como máximo un separador inicial de la segunda. No resuelve rutas absolutas, segmentos `.` o `..`, ni normaliza separadores repetidos. `iguales` considera equivalentes `/` y `\\`; cuando se ignoran mayúsculas, utiliza `std::tolower` sobre cada byte y no realiza plegado Unicode.


## `plus2/p2test.h` — Pruebas unitarias

Proporciona un pequeño sistema de pruebas para registrar grupos, evaluar expresiones y obtener un resumen de los resultados.

Incluye:

- Inicio y reinicio de la batería mediante `pruebas_comenzar`.
- Organización por grupos con `grupo_pruebas`.
- Comprobaciones con la macro `P2_TEST`.
- Verificación de excepciones con `P2_TEST_DEBE_LANZAR` y `P2_TEST_DEBE_LANZAR_IGUAL`.
- Recuento de grupos, pruebas aprobadas y fallidas.
- Código de salida mediante `resultado_pruebas`.

La implementación se activa con `P2_IMPL`, definida en una sola unidad de traducción. Las macros registran automáticamente la expresión, el archivo y la línea de cada comprobación. Los macros de excepción capturan el tipo solicitado; si no se produce ninguna excepción o se produce una de otro tipo, registran un fallo y la batería continúa. Los contadores son globales al proceso y no están sincronizados entre hilos, por lo que las pruebas deben ejecutarse secuencialmente.

### Ejemplo

```cpp
#include <stdexcept>
#include <p2test.h>

int main()
{
	p2::pruebas_comenzar();
	p2::grupo_pruebas("Matematicas");

	P2_TEST(2 + 2 == 4);
	P2_TEST_DEBE_LANZAR(throw std::runtime_error("error"), std::runtime_error);

	p2::pruebas_terminar();
	return p2::resultado_pruebas();
}
```

Este sistema no sustituye un framework de pruebas externo completo. Está pensado para mantener pruebas pequeñas y autocontenidas dentro de Plus2.


<div align="center">

```ocaml
CLIC O TOQUE ❲☰❳ PARA VER EL ESPEJO
```

</div>
<p align="right">
  [<a href="https://github.com/ninpl/plus2">espejo</a>]
</p>

## ⚙️ <samp>Configuracion</samp>

Requisitos

- C++17 o superior.
- No se prevén dependencias externas.

## 👥 Colaboradores

1. ¡Bifurcalo!
2. Crea tu rama de características: `git checkout -b my-new-feature`
3. Confirme sus cambios: `git commit -am 'Add some feature'`
4. Empuje la rama: `git push origin my-new-feature`
5. Envíe una pull request: D

El proyecto ahora es mantenido por [N9+](https://github.com/ninpl) con ayuda de los colaboradores ([lista](https://github.com/ninpl/plus2/graphs/contributors)).

<!-- ALL-CONTRIBUTORS-LIST:START - Do not remove or modify this section -->
<!-- prettier-ignore -->

| [<img src="https://avatars3.githubusercontent.com/u/7427480?s=460&u=6c19110c744836fd6265dd1b4781e6ddd22dd20a&v=4" width="100px;"/><br /><sub><b>N9+</b></sub>](https://ninpl.com/)<br />  |
 | :-----------------------------------------------------------------------------------------------------------------------------------------------------------: |

<!-- ALL-CONTRIBUTORS-LIST:END -->

## 🙏 <samp>Agradecimientos</samp>

|           |   | Inspiración y Recursos     |         |    Licencia        |
|:---------:|:-:|:-------------------------------|:--------------------|:----------:|
|  Readme | 1 | [Harry Kurn](https://github.com/owl4ce)  |   |   [GPL-3.0](https://github.com/owl4ce/dotfiles/blob/ng/LICENSE)         |
|  contributors-img  | 2 | [Suguru Inatomi](https://github.com/lacolaco)         |   | Sin Licencia |
|  Shields  | 3 | [Thaddée Tyl](https://github.com/espadrine)         |   | [CC0 LICENSE](https://github.com/badges/shields/blob/master/LICENSE) |

## 📜 <samp>Licencia</samp>

<pre align="center">
  <a href="https://github.com/ninpl/plus2/blob/master/LICENSE">MIT</a> • <a href="https://ninpl.com">ninpl.com</a> • <a href="https://github.com/ninpl">@ninpl</a>
</pre>

<pre align="center">
  <a href="#readme">VOLVER ARRIBA</a>
</pre>


## Verificación automática

La integración continua compila y ejecuta la batería de pruebas con los tres compiladores principales:

| Compilador | Entorno | Opciones |
| --- | --- | --- |
| GCC | Ubuntu | C++17, `-Wall -Wextra -Wpedantic` |
| Clang | Ubuntu | C++17, `-Wall -Wextra -Wpedantic` |
| MSVC | Windows | C++17, `/W4 /permissive- /EHsc` |

También se ejecuta una compilación con GCC y **AddressSanitizer + UndefinedBehaviorSanitizer**, incluyendo detección de fugas. Además, cada cabecera se compila en una unidad de traducción independiente mediante el objetivo `cabeceras_aisladas`, para comprobar que sus dependencias directas están declaradas y que puede incluirse por separado.

La batería actual contiene **660 comprobaciones** distribuidas entre las once cabeceras. La misma batería pasa en GCC, Clang y MSVC; la variante con GCC también se ejecuta con AddressSanitizer y UndefinedBehaviorSanitizer.

### Ejecutar las pruebas localmente

Se necesita CMake 3.31 o superior y un compilador C++17:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure --verbose
```

En Windows, CMake selecciona el generador de Visual Studio disponible. Para una configuración con MSVC desde una consola de desarrollador, se pueden ejecutar los mismos comandos.
