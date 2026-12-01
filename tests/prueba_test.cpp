#include <cstdio>
#include <stdexcept>
#include "p2test.h"

bool prueba_test()
{
	p2::pruebas_comenzar();
	p2::grupo_pruebas("p2test");

	P2_TEST(6 * 7 == 42);
	P2_TEST_DEBE_LANZAR(throw std::runtime_error("prueba"), std::runtime_error);
	P2_TEST_DEBE_LANZAR_IGUAL(throw 42, int, 42);
	P2_TEST(!p2::detalle::lanzar_esperado<std::runtime_error>([]() { throw std::invalid_argument("otro tipo"); }));
	P2_TEST(!p2::detalle::lanzar_esperado<std::runtime_error>([]() {}));
	P2_TEST(!p2::detalle::lanzar_igual<int>([]() { throw 43; }, []() { return 42; }));
	P2_TEST(!p2::detalle::lanzar_igual<int>([]() { throw std::runtime_error("otro tipo"); }, []() { return 42; }));
	P2_TEST(p2::pruebas_totales() == 8);
	P2_TEST(p2::pruebas_grupos() == 1);

	const bool correcto =
		p2::pruebas_totales() == 10 &&
		p2::pruebas_aprobadas() == 10 &&
		p2::pruebas_fallidas() == 0 &&
		p2::resultado_pruebas() == 0;

	p2::pruebas_terminar();
	std::printf("[INFO] p2test: %zu comprobaciones, %zu fallidas.\n",
		p2::pruebas_totales(), p2::pruebas_fallidas());
	return correcto;
}
