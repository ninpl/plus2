#include <cstdio>
#include <stdexcept>
#include <utility>
#include "p2lista.h"

namespace
{
	int instancias_elemento = 0;

	struct Elemento
	{
		int valor;

		Elemento() : valor(0) { ++instancias_elemento; }
		Elemento(int dato) : valor(dato) { ++instancias_elemento; }
		Elemento(const Elemento& otro) : valor(otro.valor) { ++instancias_elemento; }
		Elemento(Elemento&& otro) noexcept : valor(otro.valor) { otro.valor = -1; ++instancias_elemento; }
		~Elemento() { --instancias_elemento; }

		Elemento& operator=(const Elemento& otro) { valor = otro.valor; return *this; }
		Elemento& operator=(Elemento&& otro) noexcept { valor = otro.valor; otro.valor = -1; return *this; }
		bool operator==(const Elemento& otro) const { return valor == otro.valor; }
	};

	bool mayor_a_cinco(const int& valor) { return valor > 5; }
	bool impar(int& valor) { return (valor % 2) != 0; }

	int comparar_enteros(const void* izquierda, const void* derecha)
	{
		const int a = *static_cast<const int*>(izquierda);
		const int b = *static_cast<const int*>(derecha);
		return (a > b) - (a < b);
	}

	int instancias_excepcion = 0;

	struct ElementoMovible
	{
		int valor;
		ElementoMovible() : valor(0) {}
		explicit ElementoMovible(int dato) : valor(dato) {}
		ElementoMovible(const ElementoMovible&) = delete;
		ElementoMovible& operator=(const ElementoMovible&) = delete;
		ElementoMovible(ElementoMovible&& otro) noexcept : valor(otro.valor) { otro.valor = -1; }
		ElementoMovible& operator=(ElementoMovible&& otro) noexcept
		{
			valor = otro.valor;
			otro.valor = -1;
			return *this;
		}
	};

	struct ElementoExcepcion
	{
		int valor;
		static int copiasAntesDeFallar;
		static bool lanzarEnCopia;

		ElementoExcepcion() : valor(0) { ++instancias_excepcion; }
		explicit ElementoExcepcion(int dato) : valor(dato) { ++instancias_excepcion; }
		ElementoExcepcion(const ElementoExcepcion& otro) : valor(otro.valor)
		{
			if (lanzarEnCopia && --copiasAntesDeFallar == 0) throw std::runtime_error("copia");
			++instancias_excepcion;
		}
		ElementoExcepcion(ElementoExcepcion&& otro) noexcept(false) : valor(otro.valor)
		{
			otro.valor = -1;
			++instancias_excepcion;
		}
		ElementoExcepcion& operator=(const ElementoExcepcion& otro) { valor = otro.valor; return *this; }
		ElementoExcepcion& operator=(ElementoExcepcion&& otro) noexcept(false) { valor = otro.valor; otro.valor = -1; return *this; }
		~ElementoExcepcion() { --instancias_excepcion; }
		bool operator==(const ElementoExcepcion& otro) const { return valor == otro.valor; }
	};

	int ElementoExcepcion::copiasAntesDeFallar = -1;
	bool ElementoExcepcion::lanzarEnCopia = false;
}

bool prueba_lista()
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

	p2::lista<int> invalidas;
	bool insertFueraDeRango = false;
	try { invalidas.insert(-1); }
	catch (const std::out_of_range&) { insertFueraDeRango = true; }
	P2_VERIFICAR(insertFueraDeRango);

	p2::lista<ElementoMovible> insercionAlias;
	insercionAlias.ensure_memory(4);
	insercionAlias.add(ElementoMovible(10));
	insercionAlias.add(ElementoMovible(20));
	insercionAlias.add(ElementoMovible(30));
	insercionAlias.insert(0, std::move(insercionAlias[1]));
	P2_VERIFICAR(insercionAlias.len() == 4);
	P2_VERIFICAR(insercionAlias[0].valor == 20);
	P2_VERIFICAR(insercionAlias[1].valor == 10);
	P2_VERIFICAR(insercionAlias[2].valor == -1);
	P2_VERIFICAR(insercionAlias[3].valor == 30);

	p2::lista<ElementoMovible> insercionAliasRealojado;
	for (int i = 1; i <= 8; ++i) insercionAliasRealojado.add(ElementoMovible(i * 10));
	P2_VERIFICAR(insercionAliasRealojado.len() == insercionAliasRealojado.allocsize());
	insercionAliasRealojado.insert(3, std::move(insercionAliasRealojado[1]));
	P2_VERIFICAR(insercionAliasRealojado.len() == 9);
	P2_VERIFICAR(insercionAliasRealojado[1].valor == -1);
	P2_VERIFICAR(insercionAliasRealojado[3].valor == 20);

	p2::lista<int> numeros;
	numeros.add() = 10;
	numeros.add() = 20;
	numeros.add(30);
	P2_VERIFICAR(numeros.len() == 3);
	P2_VERIFICAR(numeros[1] == 20);
	numeros[2] = 50;
	P2_VERIFICAR(numeros[2] == 50);
	P2_VERIFICAR(numeros.indexof(20) == 1);
	P2_VERIFICAR(numeros.indexof(15) == -1);
	P2_VERIFICAR(numeros.contains(20));
	P2_VERIFICAR(!numeros.contains(15));

	p2::lista<int> copia(numeros);
	P2_VERIFICAR(copia.len() == 3);
	P2_VERIFICAR(&copia[0] != &numeros[0]);
	P2_VERIFICAR(copia[0] == numeros[0]);
	copia.clear();
	P2_VERIFICAR(copia.len() == 0);
	P2_VERIFICAR(copia.empty());
	P2_VERIFICAR(numeros[1] == 20);

	copia = { 4, 5, 6 };
	P2_VERIFICAR(copia.len() == 3);
	P2_VERIFICAR(copia[2] == 6);
	copia = numeros;
	P2_VERIFICAR(copia.len() == 3);
	P2_VERIFICAR(copia[2] == 50);

	p2::lista<int> movimientos;
	movimientos.add(8);
	movimientos.add(9);
	p2::lista<int> movida(std::move(movimientos));
	P2_VERIFICAR(movimientos.empty());
	P2_VERIFICAR(movida.len() == 2);
	P2_VERIFICAR(movida[1] == 9);

	p2::lista<int> eliminaciones = { 0, 0, 1, 2, 3, 4, 5, 6 };
	int* bufferEliminaciones = eliminaciones.data();
	const size_t capacidadEliminaciones = eliminaciones.allocsize();
	eliminaciones.remove(0);
	P2_VERIFICAR(eliminaciones.len() == 7);
	P2_VERIFICAR(eliminaciones[0] == 0);
	P2_VERIFICAR(eliminaciones[1] == 1);
	eliminaciones.remove(6);
	P2_VERIFICAR(eliminaciones.len() == 6);
	P2_VERIFICAR(eliminaciones[5] == 5);
	eliminaciones.remove(2);
	P2_VERIFICAR(eliminaciones.len() == 5);
	P2_VERIFICAR(eliminaciones[2] == 3);
	eliminaciones.remove(40);
	P2_VERIFICAR(eliminaciones.len() == 5);
	P2_VERIFICAR(eliminaciones.data() == bufferEliminaciones);
	P2_VERIFICAR(eliminaciones.allocsize() == capacidadEliminaciones);

	p2::lista<int> insertados = { 0, 1, 2, 3 };
	int* bufferInsertados = insertados.data();
	const size_t capacidadInsertados = insertados.allocsize();
	insertados.insert(1, 100);
	P2_VERIFICAR(insertados[0] == 0);
	P2_VERIFICAR(insertados[1] == 100);
	P2_VERIFICAR(insertados[2] == 1);
	insertados.insert(3, 200);
	P2_VERIFICAR(insertados[3] == 200);
	insertados.insert(5, 400);
	P2_VERIFICAR(insertados[5] == 400);
	insertados.insert(2) = 150;
	P2_VERIFICAR(insertados[2] == 150);
	P2_VERIFICAR(insertados.len() == 8);
	P2_VERIFICAR(insertados.data() == bufferInsertados);
	P2_VERIFICAR(insertados.allocsize() == capacidadInsertados);

	p2::lista<int> pila;
	pila.push() = 5;
	pila.push() = 10;
	pila.push() = 15;
	P2_VERIFICAR(pila.len() == 3);
	P2_VERIFICAR(pila.top() == 15);
	P2_VERIFICAR(pila.pop() == 15);
	P2_VERIFICAR(pila.pop() == 10);
	P2_VERIFICAR(pila.top() == 5);

	p2::lista<int> ordenados = { 7, 2, 9, 1, 5 };
	ordenados.sort(comparar_enteros);
	P2_VERIFICAR(ordenados[0] == 1);
	P2_VERIFICAR(ordenados[4] == 9);
	P2_VERIFICAR(ordenados.data() != nullptr);
	P2_VERIFICAR(ordenados.any(mayor_a_cinco));
	P2_VERIFICAR(ordenados.any(impar));

	int suma = 0;
	for (int valor : ordenados) suma += valor;
	P2_VERIFICAR(suma == 24);

	const p2::lista<int>& vistaConstante = ordenados;
	int cantidad = 0;
	for (p2::lista<int>::constiterator it = vistaConstante.begin(); it != vistaConstante.end(); ++it) ++cantidad;
	P2_VERIFICAR(cantidad == 5);

	{
		p2::lista<Elemento> objetos;
		objetos.add().valor = 10;
		P2_VERIFICAR(instancias_elemento == 1);
		p2::lista<Elemento> duplicados(objetos);
		P2_VERIFICAR(instancias_elemento == 2);
		duplicados.clear();
		P2_VERIFICAR(instancias_elemento == 1);
		objetos.remove(0);
		P2_VERIFICAR(instancias_elemento == 0);
	}

	P2_VERIFICAR(instancias_elemento == 0);

	{
		p2::lista<ElementoExcepcion> elementos;
		elementos.add().valor = 10;
		elementos.add().valor = 20;
		ElementoExcepcion nuevo(15);

		ElementoExcepcion::copiasAntesDeFallar = 2;
		ElementoExcepcion::lanzarEnCopia = true;
		bool insercionFallida = false;
		try { elementos.insert(1, nuevo); }
		catch (const std::runtime_error&) { insercionFallida = true; }
		ElementoExcepcion::lanzarEnCopia = false;
		P2_VERIFICAR(insercionFallida);
		P2_VERIFICAR(elementos.len() == 2);
		P2_VERIFICAR(elementos[0].valor == 10 && elementos[1].valor == 20);

		ElementoExcepcion::copiasAntesDeFallar = 1;
		ElementoExcepcion::lanzarEnCopia = true;
		bool eliminacionFallida = false;
		try { elementos.remove(0); }
		catch (const std::runtime_error&) { eliminacionFallida = true; }
		ElementoExcepcion::lanzarEnCopia = false;
		P2_VERIFICAR(eliminacionFallida);
		P2_VERIFICAR(elementos.len() == 2);
		P2_VERIFICAR(elementos[0].valor == 10 && elementos[1].valor == 20);

		ElementoExcepcion::copiasAntesDeFallar = 1;
		ElementoExcepcion::lanzarEnCopia = true;
		bool reservaFallida = false;
		try { elementos.ensure_memory(elementos.allocsize() + 1); }
		catch (const std::runtime_error&) { reservaFallida = true; }
		ElementoExcepcion::lanzarEnCopia = false;
		P2_VERIFICAR(reservaFallida);
		P2_VERIFICAR(elementos.len() == 2);
		P2_VERIFICAR(elementos[0].valor == 10 && elementos[1].valor == 20);

		elementos.insert(1, nuevo);
		P2_VERIFICAR(elementos.len() == 3 && elementos[1].valor == 15);
		elementos.remove(1);
		P2_VERIFICAR(elementos.len() == 2 && elementos[1].valor == 20);
	}
	P2_VERIFICAR(instancias_excepcion == 0);

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2lista: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
