#include <cstdio>
#include <functional>
#include <utility>
#include "p2func.h"

namespace
{
	int funcion_doble(int valor) { return valor * 2; }

	struct SinValorPredeterminado
	{
		SinValorPredeterminado() = delete;
	};
}

bool prueba_func()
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

	p2::func<void()> funcion;
	P2_VERIFICAR(funcion == nullptr);
	P2_VERIFICAR(!(bool)funcion);
	funcion();
	P2_VERIFICAR(true);

	int numero = 0;
	funcion = [&numero]() { numero = 10; };
	P2_VERIFICAR(funcion != nullptr);
	P2_VERIFICAR(numero == 0);
	funcion();
	P2_VERIFICAR(numero == 10);

	p2::func<int(int)> duplicar = funcion_doble;
	P2_VERIFICAR(duplicar != nullptr);
	P2_VERIFICAR(duplicar(5) == 10);

	p2::func<int(int, int)> sumar = [](int a, int b) { return a + b; };
	P2_VERIFICAR(sumar(12, 8) == 20);

	p2::func<int()> contador = [valor = 0]() mutable { return ++valor; };
	p2::func<int()> copia = contador;
	P2_VERIFICAR(contador() == 1);
	P2_VERIFICAR(copia() == 1);
	P2_VERIFICAR(contador() == 2);
	P2_VERIFICAR(copia() == 2);

	p2::func<int()> asignada;
	asignada = contador;
	P2_VERIFICAR(asignada() == 1);
	P2_VERIFICAR(contador() == 3);

	p2::func<int()> movida = std::move(asignada);
	P2_VERIFICAR(asignada == nullptr);
	P2_VERIFICAR(movida != nullptr);
	P2_VERIFICAR(movida() == 2);

	movida = std::move(movida);
	P2_VERIFICAR(movida != nullptr);
	P2_VERIFICAR(movida() == 3);

	p2::func<int()> otra;
	otra = std::move(movida);
	P2_VERIFICAR(movida == nullptr);
	P2_VERIFICAR(otra() == 4);

	otra = nullptr;
	P2_VERIFICAR(otra == nullptr);
	P2_VERIFICAR(otra() == 0);

	p2::func<int()> vacia;
	bool excepcion = false;
	try { (void)vacia(); }
	catch (const std::bad_function_call&) { excepcion = true; }
	P2_VERIFICAR(excepcion);

	p2::func<SinValorPredeterminado()> vaciaSinValor;
	excepcion = false;
	try { (void)vaciaSinValor(); }
	catch (const std::bad_function_call&) { excepcion = true; }
	P2_VERIFICAR(excepcion);

	p2::func<void(int&)> modificar = [](int& valor) { valor += 5; };
	int mutableValor = 7;
	modificar(mutableValor);
	P2_VERIFICAR(mutableValor == 12);

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2func: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
