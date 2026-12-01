#include <cstdio>
#include <functional>
#include <stdexcept>
#include <utility>
#include "p2func.h"

namespace
{
	int funcion_doble(int valor) { return valor * 2; }

	struct SinValorPredeterminado
	{
		SinValorPredeterminado() = delete;
	};

	struct ObjetoMetodo
	{
		int valor = 0;
		int duplicar(int dato) const { return dato * 2; }
	};

	struct FuncionCopiableConFallo
	{
		static bool lanzar;
		int valor;

		explicit FuncionCopiableConFallo(int numero) : valor(numero) {}
		FuncionCopiableConFallo(const FuncionCopiableConFallo& otra) : valor(otra.valor)
		{
			if (lanzar) throw std::runtime_error("copia");
		}
		int operator()() const { return valor; }
	};

	bool FuncionCopiableConFallo::lanzar = false;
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

	using FuncionDoble = int(*)(int);
	FuncionDoble funcionNula = nullptr;
	p2::func<int(int)> vaciaPorPuntero = funcionNula;
	P2_VERIFICAR(vaciaPorPuntero == nullptr);
	P2_VERIFICAR(vaciaPorPuntero(5) == 0);

	p2::func<int(int)> duplicar = funcion_doble;
	P2_VERIFICAR(duplicar != nullptr);
	P2_VERIFICAR(duplicar(5) == 10);
	duplicar = funcionNula;
	P2_VERIFICAR(duplicar == nullptr);

	std::function<int(int)> funcionStdVacia;
	p2::func<int(int)> wrapperStdVacio = funcionStdVacia;
	P2_VERIFICAR(wrapperStdVacio == nullptr);
	std::function<long(int)> funcionStdCompatibleVacia;
	p2::func<int(int)> wrapperStdCompatible = funcionStdCompatibleVacia;
	P2_VERIFICAR(wrapperStdCompatible == nullptr);
	p2::func<int(int)> asignacionStdVacia = funcion_doble;
	asignacionStdVacia = funcionStdCompatibleVacia;
	P2_VERIFICAR(asignacionStdVacia == nullptr);

	using MetodoDuplicar = int(ObjetoMetodo::*)(int) const;
	MetodoDuplicar metodoNulo = nullptr;
	p2::func<int(const ObjetoMetodo&, int)> wrapperMetodoNulo = metodoNulo;
	P2_VERIFICAR(wrapperMetodoNulo == nullptr);

	using MiembroValor = int ObjetoMetodo::*;
	MiembroValor miembroNulo = nullptr;
	p2::func<int(const ObjetoMetodo&)> wrapperMiembroNulo = miembroNulo;
	P2_VERIFICAR(wrapperMiembroNulo == nullptr);
	P2_VERIFICAR(wrapperMiembroNulo(ObjetoMetodo{}) == 0);

	MiembroValor miembroValor = &ObjetoMetodo::valor;
	p2::func<int(const ObjetoMetodo&)> wrapperMiembro = miembroValor;
	ObjetoMetodo objetoMetodo;
	objetoMetodo.valor = 37;
	P2_VERIFICAR(wrapperMiembro != nullptr);
	P2_VERIFICAR(wrapperMiembro(objetoMetodo) == 37);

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
	P2_VERIFICAR(asignada() == 3);
	P2_VERIFICAR(contador() == 3);

	p2::func<int()> movida = std::move(asignada);
	P2_VERIFICAR(asignada == nullptr);
	P2_VERIFICAR(movida != nullptr);
	P2_VERIFICAR(movida() == 4);

	p2::func<int()>& misma = movida;
	movida = std::move(misma);
	P2_VERIFICAR(movida != nullptr);
	P2_VERIFICAR(movida() == 5);

	p2::func<int()> otra;
	otra = std::move(movida);
	P2_VERIFICAR(movida == nullptr);
	P2_VERIFICAR(otra() == 6);

	otra = nullptr;
	P2_VERIFICAR(otra == nullptr);
	P2_VERIFICAR(otra() == 0);

	p2::func<int()> vacia;
	P2_VERIFICAR(vacia() == 0);

	p2::func<int()> objetivoFragil = FuncionCopiableConFallo(11);
	p2::func<int()> destinoFragil = []() { return 7; };
	FuncionCopiableConFallo::lanzar = true;
	bool copiaLanzada = false;
	try { destinoFragil = objetivoFragil; }
	catch (const std::runtime_error&) { copiaLanzada = true; }
	FuncionCopiableConFallo::lanzar = false;
	P2_VERIFICAR(copiaLanzada);
	P2_VERIFICAR(destinoFragil() == 7);
	P2_VERIFICAR(objetivoFragil() == 11);

	bool excepcion = false;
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
