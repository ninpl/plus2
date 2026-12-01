#include <cstdio>
#include "p2ruta.h"

bool prueba_ruta()
{
	bool correcto = true;
	int total = 0;
	int fallidas = 0;

#define P2_VERIFICAR(condicion) do { \
	++total; \
	if (!(condicion)) { \
		++fallidas; \
		std::printf("[ERROR] %s:%d: %s\n", __FILE__, __LINE__, #condicion); \
	} \
} while (0)

	P2_VERIFICAR(p2::ruta::obtener_extension("hello.txt") == ".txt");
	P2_VERIFICAR(p2::ruta::obtener_extension("hello/test/example.txt") == ".txt");
	P2_VERIFICAR(p2::ruta::obtener_extension("hello/test.zip/example.txt") == ".txt");
	P2_VERIFICAR(p2::ruta::obtener_extension("C:\\Users\\Plus2\\Desktop\\hello/test/example.txt") == ".txt");
	P2_VERIFICAR(p2::ruta::obtener_extension("hello") == "");
	P2_VERIFICAR(p2::ruta::obtener_extension("hello.") == ".");
	P2_VERIFICAR(p2::ruta::obtener_extension(".config") == "");
	P2_VERIFICAR(p2::ruta::obtener_extension(".config.local") == ".local");
	P2_VERIFICAR(p2::ruta::obtener_extension(".") == "");
	P2_VERIFICAR(p2::ruta::obtener_extension("..") == "");
	P2_VERIFICAR(p2::ruta::obtener_extension("") == "");

	P2_VERIFICAR(p2::ruta::tiene_extension("hello.txt"));
	P2_VERIFICAR(p2::ruta::tiene_extension("hello."));
	P2_VERIFICAR(!p2::ruta::tiene_extension("hello"));
	P2_VERIFICAR(!p2::ruta::tiene_extension(".config"));
	P2_VERIFICAR(!p2::ruta::tiene_extension("."));
	P2_VERIFICAR(!p2::ruta::tiene_extension(".."));
	P2_VERIFICAR(!p2::ruta::tiene_extension("test.zip/hello"));
	P2_VERIFICAR(!p2::ruta::tiene_extension(""));

	P2_VERIFICAR(p2::ruta::cambiar_extension("hello.txt", "png") == "hello.png");
	P2_VERIFICAR(p2::ruta::cambiar_extension("hello.", ".png") == "hello.png");
	P2_VERIFICAR(p2::ruta::cambiar_extension("hello", "png") == "hello.png");
	P2_VERIFICAR(p2::ruta::cambiar_extension("hello", ".png") == "hello.png");
	P2_VERIFICAR(p2::ruta::cambiar_extension(".config", "yaml") == ".config.yaml");
	P2_VERIFICAR(p2::ruta::cambiar_extension("test.zip/hello.txt", "png") == "test.zip/hello.png");
	P2_VERIFICAR(p2::ruta::cambiar_extension("", "zip") == ".zip");
	P2_VERIFICAR(p2::ruta::cambiar_extension("", "") == ".");

	P2_VERIFICAR(p2::ruta::quitar_extension("hello.txt") == "hello");
	P2_VERIFICAR(p2::ruta::quitar_extension("hello.") == "hello");
	P2_VERIFICAR(p2::ruta::quitar_extension(".config") == ".config");
	P2_VERIFICAR(p2::ruta::quitar_extension(".") == ".");
	P2_VERIFICAR(p2::ruta::quitar_extension("..") == "..");
	P2_VERIFICAR(p2::ruta::quitar_extension("hello") == "hello");
	P2_VERIFICAR(p2::ruta::quitar_extension("test.zip/hello.txt") == "test.zip/hello");
	P2_VERIFICAR(p2::ruta::quitar_extension("test.zip/hello.") == "test.zip/hello");
	P2_VERIFICAR(p2::ruta::quitar_extension("test.zip/hello") == "test.zip/hello");
	P2_VERIFICAR(p2::ruta::quitar_extension("") == "");

	P2_VERIFICAR(p2::ruta::unir("foo", "bar") == "foo/bar");
	P2_VERIFICAR(p2::ruta::unir("foo/", "bar") == "foo/bar");
	P2_VERIFICAR(p2::ruta::unir("foo", "/bar") == "foo/bar");
	P2_VERIFICAR(p2::ruta::unir("foo/", "") == "foo/");
	P2_VERIFICAR(p2::ruta::unir("foo", "") == "foo");
	P2_VERIFICAR(p2::ruta::unir("", "foo") == "foo");
	P2_VERIFICAR(p2::ruta::unir("", "/foo") == "/foo");
	P2_VERIFICAR(p2::ruta::unir("", "") == "");
	P2_VERIFICAR(p2::ruta::unir("foo\\", "\\bar") == "foo\\bar");

	P2_VERIFICAR(p2::ruta::iguales("foo/bar/hello.txt", "foo\\bar\\hello.txt", true));
	P2_VERIFICAR(p2::ruta::iguales("foo/bar/Hello.txt", "foo\\bar\\hello.txt", false));
	P2_VERIFICAR(!p2::ruta::iguales("foo/bar/Helloo.txt", "foo\\bar\\hello.txt", false));
	P2_VERIFICAR(!p2::ruta::iguales("foobar/Hello.txt", "foo\\bar\\Hello.txt", true));
	P2_VERIFICAR(p2::ruta::iguales("", "", true));
	P2_VERIFICAR(!p2::ruta::iguales("foo", "foobar", false));

	P2_VERIFICAR(p2::ruta::obtener_directorio("hello/world/foo.txt") == "hello/world/");
	P2_VERIFICAR(p2::ruta::obtener_directorio("hello/world/") == "hello/world/");
	P2_VERIFICAR(p2::ruta::obtener_directorio("hello/world") == "hello/");
	P2_VERIFICAR(p2::ruta::obtener_directorio("hello/") == "hello/");
	P2_VERIFICAR(p2::ruta::obtener_directorio("hello") == "");
	P2_VERIFICAR(p2::ruta::obtener_directorio("") == "");
	P2_VERIFICAR(p2::ruta::obtener_directorio("C:\\Users\\archivo.txt") == "C:\\Users\\");

	P2_VERIFICAR(p2::ruta::obtener_nombre_archivo("hello/world/foo.txt") == "foo.txt");
	P2_VERIFICAR(p2::ruta::obtener_nombre_archivo("hello/world/") == "");
	P2_VERIFICAR(p2::ruta::obtener_nombre_archivo("hello") == "hello");
	P2_VERIFICAR(p2::ruta::obtener_nombre_archivo("") == "");

	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("hello/world/foo.txt") == "foo");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("hello/world/foo") == "foo");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("hello/world/.config") == ".config");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("hello/world/.config.local") == ".config");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension(".") == ".");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("..") == "..");
	P2_VERIFICAR(p2::ruta::obtener_nombre_sin_extension("hello/world/") == "");

	const char rutaLimitada[] = "folder/asset.pngRESTO";
	const p2::stringview vistaLimitada(rutaLimitada, 16);
	P2_VERIFICAR(p2::ruta::obtener_extension(vistaLimitada) == ".png");
	P2_VERIFICAR(p2::ruta::obtener_nombre_archivo(vistaLimitada) == "asset.png");
	P2_VERIFICAR(p2::ruta::quitar_extension(vistaLimitada) == "folder/asset");

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2ruta: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
