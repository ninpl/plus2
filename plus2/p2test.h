#pragma once

#include <cstddef>
#include <utility>

namespace p2
{
	namespace detalle
	{
		template<typename TExcepcion, typename TFuncion>
		inline bool lanzar_esperado(TFuncion&& funcion)
		{
			try {
				std::forward<TFuncion>(funcion)();
			}
			catch (const TExcepcion&) {
				return true;
			}
			catch (...) {
				return false;
			}
			return false;
		}

		template<typename TExcepcion, typename TFuncion, typename TEsperado>
		inline bool lanzar_igual(TFuncion&& funcion, TEsperado&& esperado)
		{
			try {
				std::forward<TFuncion>(funcion)();
			}
			catch (const TExcepcion& excepcion) {
				return excepcion == std::forward<TEsperado>(esperado)();
			}
			catch (...) {
				return false;
			}
			return false;
		}
	}

	/// Reinicia los contadores de la batería de pruebas.
	void pruebas_comenzar();

	/// Inicia un grupo de pruebas con el nombre indicado.
	void grupo_pruebas(const char* grupo);

	/// Registra el resultado de una comprobación.
	void verificar_prueba(bool condicion, const char* codigo, const char* archivo, int linea);

	/// Imprime el resumen de la batería actual.
	void pruebas_terminar();

	/// Devuelve cero si no se ha registrado ningún fallo.
	int resultado_pruebas();

	size_t pruebas_grupos();
	size_t pruebas_totales();
	size_t pruebas_aprobadas();
	size_t pruebas_fallidas();
}

#define P2_TEST(condicion) \
	p2::verificar_prueba(static_cast<bool>(condicion), #condicion, __FILE__, __LINE__)

#define P2_TEST_DEBE_LANZAR(codigo, tipo) do { \
	p2::verificar_prueba(p2::detalle::lanzar_esperado<tipo>([&]() { codigo; }), \
		#codigo " debe lanzar " #tipo, __FILE__, __LINE__); \
} while (0)

#define P2_TEST_DEBE_LANZAR_IGUAL(codigo, tipo, esperado) do { \
	p2::verificar_prueba(p2::detalle::lanzar_igual<tipo>([&]() { codigo; }, [&]() { return (esperado); }), \
		#codigo " debe lanzar " #tipo " con el valor esperado", __FILE__, __LINE__); \
} while (0)

#ifdef P2_IMPL

#include <cstdio>

namespace p2
{
	namespace detalle
	{
		static const char* nombre_grupo_pruebas = "Pruebas";
		static size_t cantidad_grupos_pruebas = 0;
		static size_t cantidad_pruebas = 0;
		static size_t cantidad_pruebas_aprobadas = 0;
		static size_t cantidad_pruebas_fallidas = 0;
	}

	void pruebas_comenzar()
	{
		detalle::nombre_grupo_pruebas = "Pruebas";
		detalle::cantidad_grupos_pruebas = 0;
		detalle::cantidad_pruebas = 0;
		detalle::cantidad_pruebas_aprobadas = 0;
		detalle::cantidad_pruebas_fallidas = 0;
	}

	void grupo_pruebas(const char* grupo)
	{
		detalle::nombre_grupo_pruebas = grupo != nullptr ? grupo : "Sin nombre";
		std::printf("%s:\n", detalle::nombre_grupo_pruebas);
		++detalle::cantidad_grupos_pruebas;
	}

	void verificar_prueba(bool condicion, const char* codigo, const char* archivo, int linea)
	{
		++detalle::cantidad_pruebas;
		if (condicion) {
			std::printf("    [OK] %s\n", codigo != nullptr ? codigo : "(sin expresion)");
			++detalle::cantidad_pruebas_aprobadas;
		}
		else {
			std::printf("  [ERROR] %s (%s:%d)\n",
				codigo != nullptr ? codigo : "(sin expresion)",
				archivo != nullptr ? archivo : "(archivo desconocido)", linea);
			++detalle::cantidad_pruebas_fallidas;
		}
	}

	void pruebas_terminar()
	{
		std::printf("\nResultados de las pruebas en %zu grupos:\n", detalle::cantidad_grupos_pruebas);
		std::printf("  %zu totales\n", detalle::cantidad_pruebas);
		std::printf("  %zu aprobadas\n", detalle::cantidad_pruebas_aprobadas);
		std::printf("  %zu fallidas\n", detalle::cantidad_pruebas_fallidas);
	}

	int resultado_pruebas() { return detalle::cantidad_pruebas_fallidas == 0 ? 0 : 1; }
	size_t pruebas_grupos() { return detalle::cantidad_grupos_pruebas; }
	size_t pruebas_totales() { return detalle::cantidad_pruebas; }
	size_t pruebas_aprobadas() { return detalle::cantidad_pruebas_aprobadas; }
	size_t pruebas_fallidas() { return detalle::cantidad_pruebas_fallidas; }
}

#endif // P2_IMPL
