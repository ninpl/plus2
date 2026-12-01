#include <cstdio>
#include <cstdint>
#include <cerrno>
#include <cstring>
#include "p2archivo.h"

namespace
{
	struct DatosBinarios
	{
		uint32_t primero;
		uint16_t segundo;
		uint16_t tercero;
	};
}

bool prueba_archivo()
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

	const char* rutaBinaria = "plus2_prueba.bin";
	const char* rutaTexto = "plus2_prueba.txt";
	const char* rutaCR = "plus2_prueba_cr.txt";
	std::remove(rutaBinaria);
	std::remove(rutaTexto);
	std::remove(rutaCR);

	P2_VERIFICAR(!p2::archivo_existe(rutaBinaria));

	bool errorApertura = false;
	try {
		p2::archivo inexistente("plus2_archivo_que_no_existe.bin");
		inexistente.open(p2::modo_archivo::lectura);
	}
	catch (const p2::excepcion_archivo& error) {
		errorApertura = error.posix_error() != 0;
		P2_VERIFICAR(error.posix_error_string() != nullptr);
	}
	P2_VERIFICAR(errorApertura);

	{
		p2::archivo archivo(rutaBinaria);
		archivo.open(p2::modo_archivo::escritura);
		P2_VERIFICAR(archivo.get_mode() == p2::modo_archivo::escritura);

		const DatosBinarios datos{ 0xC0DECA77, 42, 99 };
		archivo.write(datos);
		P2_VERIFICAR(archivo.pos() == sizeof(DatosBinarios));
		P2_VERIFICAR(archivo.size() == sizeof(DatosBinarios));
		P2_VERIFICAR(archivo.eof());
		archivo.flush();
		archivo.close();
		P2_VERIFICAR(archivo.get_mode() == p2::modo_archivo::ninguno);

		archivo.open(p2::modo_archivo::lectura);
		P2_VERIFICAR(archivo.get_mode() == p2::modo_archivo::lectura);
		P2_VERIFICAR(archivo.size() == sizeof(DatosBinarios));
		P2_VERIFICAR(archivo.pos() == 0);
		P2_VERIFICAR(!archivo.eof());

		const DatosBinarios leidos = archivo.read<DatosBinarios>();
		P2_VERIFICAR(leidos.primero == datos.primero);
		P2_VERIFICAR(leidos.segundo == datos.segundo);
		P2_VERIFICAR(leidos.tercero == datos.tercero);
		P2_VERIFICAR(archivo.eof());
		archivo.close();
	}

	{
		p2::archivo parcial(rutaBinaria);
		parcial.open(p2::modo_archivo::lectura);
		parcial.set_pos(parcial.size() - 2);
		uint32_t destino = 0xAABBCCDD;
		bool lecturaIncompleta = false;
		try { parcial.read(destino); }
		catch (const p2::excepcion_archivo&) { lecturaIncompleta = true; }
		P2_VERIFICAR(lecturaIncompleta);
		P2_VERIFICAR(destino == 0xAABBCCDD);
		parcial.close();

		size_t tamanoCerrado = 123;
		P2_VERIFICAR(parcial.readtoend(&tamanoCerrado) == nullptr);
		P2_VERIFICAR(tamanoCerrado == 0);
	}

	{
		p2::archivo abierto(rutaBinaria);
		abierto.open(p2::modo_archivo::lectura);
		bool modoInvalidoConRuta = false;
		try { abierto.open(rutaTexto, p2::modo_archivo::ninguno); }
		catch (const p2::excepcion_archivo&) { modoInvalidoConRuta = true; }
		P2_VERIFICAR(modoInvalidoConRuta);
		P2_VERIFICAR(abierto.get_mode() == p2::modo_archivo::lectura);

		bool modoDesconocido = false;
		try { abierto.open(static_cast<p2::modo_archivo>(255)); }
		catch (const p2::excepcion_archivo&) { modoDesconocido = true; }
		P2_VERIFICAR(modoDesconocido);
		P2_VERIFICAR(abierto.get_mode() == p2::modo_archivo::lectura);
		P2_VERIFICAR(abierto.read<DatosBinarios>().primero == 0xC0DECA77);
		abierto.close();
	}

	P2_VERIFICAR(p2::archivo_existe(rutaBinaria));
	P2_VERIFICAR(p2::tamano_archivo(rutaBinaria) == sizeof(DatosBinarios));

	{
		p2::archivo texto(rutaTexto);
		texto.open(p2::modo_archivo::escritura);
		texto.set_newline(p2::modo_salto_linea::crlf);
		texto.writeline("Linea 1");
		texto.writeline("Linea 2");
		texto.set_newline(p2::modo_salto_linea::lf);
		texto.writeline("Linea 3");
		texto.writeformat("Codigo: %d", 42);
		texto.writeline();
		texto.close();
	}

	{
		p2::archivo texto(rutaTexto);
		texto.open(p2::modo_archivo::lectura);
		P2_VERIFICAR(std::strcmp(texto.readline(), "Linea 1") == 0);
		P2_VERIFICAR(std::strcmp(texto.readline(), "Linea 2") == 0);
		P2_VERIFICAR(std::strcmp(texto.readline(), "Linea 3") == 0);
		P2_VERIFICAR(std::strcmp(texto.readline(), "Codigo: 42") == 0);
		P2_VERIFICAR(texto.eof());

		texto.set_pos(0);
		size_t tamanoLeido = 0;
		const char* contenido = texto.readtoend(&tamanoLeido);
		P2_VERIFICAR(contenido != nullptr);
		P2_VERIFICAR(tamanoLeido == texto.size());
		P2_VERIFICAR(std::strstr(contenido, "Linea 1\r\nLinea 2\r\nLinea 3\n") != nullptr);
		texto.close();
	}

	{
		p2::archivo texto(rutaTexto);
		texto.open(p2::modo_archivo::agregar);
		texto.writeline("Linea 5");
		texto.close();
		P2_VERIFICAR(p2::tamano_archivo(rutaTexto) > 0);
	}

	{
		p2::archivo texto(rutaTexto);
		texto.open(p2::modo_archivo::lectura);
		texto.set_pos(p2::tamano_archivo(rutaTexto) - 8);
		P2_VERIFICAR(std::strcmp(texto.readline(), "Linea 5") == 0);
		texto.close();
	}

	{
		p2::archivo cr(rutaCR);
		cr.open(p2::modo_archivo::escritura);
		cr.writestring("Linea CR\r");
		cr.close();

		cr.open(p2::modo_archivo::lectura);
		P2_VERIFICAR(std::strcmp(cr.readline(), "Linea CR") == 0);
		P2_VERIFICAR(cr.eof());
		cr.close();
		std::remove(rutaCR);

		p2::archivo origen(rutaBinaria);
		origen.open(p2::modo_archivo::lectura);
		p2::archivo movido(std::move(origen));
		P2_VERIFICAR(origen.get_mode() == p2::modo_archivo::ninguno);
		P2_VERIFICAR(movido.get_mode() == p2::modo_archivo::lectura);
		P2_VERIFICAR(movido.read<DatosBinarios>().primero == 0xC0DECA77);
		movido.close();

		p2::archivo asignado(rutaTexto);
		asignado.open(p2::modo_archivo::lectura);
		p2::archivo segundoOrigen(rutaBinaria);
		segundoOrigen.open(p2::modo_archivo::lectura);
		asignado = std::move(segundoOrigen);
		P2_VERIFICAR(segundoOrigen.get_mode() == p2::modo_archivo::ninguno);
		P2_VERIFICAR(asignado.get_mode() == p2::modo_archivo::lectura);
		P2_VERIFICAR(asignado.read<DatosBinarios>().tercero == 99);
		p2::archivo& mismaAsignada = asignado;
		asignado = std::move(mismaAsignada);
		P2_VERIFICAR(asignado.get_mode() == p2::modo_archivo::lectura);
		asignado.close();
	}

	std::remove(rutaBinaria);
	std::remove(rutaTexto);
	P2_VERIFICAR(!p2::archivo_existe(rutaBinaria));
	P2_VERIFICAR(!p2::archivo_existe(rutaTexto));

#if SIZE_MAX > UINT32_MAX
	const char* rutaGrande = "plus2_archivo_grande.bin";
	std::remove(rutaGrande);
	const size_t posicionGrande = (static_cast<size_t>(2) << 30) + 16;
	const size_t posicionFormato = posicionGrande + 128;
	{
		p2::archivo grande(rutaGrande);
		grande.open(p2::modo_archivo::escritura);
		grande.set_pos(posicionGrande);
		const char marca = 'X';
		P2_VERIFICAR(grande.write(&marca, 1) == 1);
		P2_VERIFICAR(grande.pos() == posicionGrande + 1);
		P2_VERIFICAR(grande.size() == posicionGrande + 1);
		grande.set_pos(posicionFormato);
		grande.writeformat("Fmt:%d", 42);
		P2_VERIFICAR(grande.pos() == posicionFormato + 6);
		P2_VERIFICAR(grande.size() == posicionFormato + 6);
		grande.close();
	}
	P2_VERIFICAR(p2::tamano_archivo(rutaGrande) == posicionFormato + 6);
	{
		p2::archivo grande(rutaGrande);
		grande.open(p2::modo_archivo::lectura);
		grande.set_pos(posicionGrande);
		char marca = 0;
		P2_VERIFICAR(grande.read(&marca, 1) == 1);
		P2_VERIFICAR(marca == 'X');
		grande.set_pos(posicionFormato);
		char formato[7] = {};
		P2_VERIFICAR(grande.read(formato, 6) == 6);
		P2_VERIFICAR(std::strcmp(formato, "Fmt:42") == 0);
		grande.close();
	}
	std::remove(rutaGrande);
	P2_VERIFICAR(!p2::archivo_existe(rutaGrande));
#endif

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2archivo: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
