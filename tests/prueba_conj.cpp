#include <cstdio>
#include <utility>
#include <type_traits>
#include "p2string.h"
#include "p2conj.h"

namespace
{
	struct HashConjuntoColision
	{
		static uint64_t hash(int) { return 11; }
	};

	int instancias_conjunto = 0;

	struct ElementoConjunto
	{
		int num;

		ElementoConjunto() : num(0) { ++instancias_conjunto; }
		ElementoConjunto(const ElementoConjunto& otro) : num(otro.num) { ++instancias_conjunto; }
		ElementoConjunto(ElementoConjunto&& otro) noexcept : num(otro.num) { otro.num = -1; ++instancias_conjunto; }
		~ElementoConjunto() { --instancias_conjunto; }

		ElementoConjunto& operator=(const ElementoConjunto& otro) { num = otro.num; return *this; }
		ElementoConjunto& operator=(ElementoConjunto&& otro) noexcept { num = otro.num; otro.num = -1; return *this; }
		bool operator==(const ElementoConjunto& otro) const { return num == otro.num; }
	};

	struct HashElementoConjunto
	{
		static uint64_t hash(const ElementoConjunto& valor) { return static_cast<uint64_t>(valor.num); }
	};
}

using entrada_prueba_conj = p2::conj<int>::entry;
static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<entrada_prueba_conj&>().hash())>>,
	"Los hashes de p2::conj deben ser inmutables");
static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<entrada_prueba_conj&>().value())>>,
	"Los valores de p2::conj deben ser inmutables");

bool prueba_conj()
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

	p2::conj<p2::string> conjunto;
	P2_VERIFICAR(conjunto.len() == 0);
	P2_VERIFICAR(conjunto.empty());
	conjunto.add("hello");
	conjunto.add("world");
	P2_VERIFICAR(conjunto.len() == 2);
	P2_VERIFICAR(conjunto.contains("hello"));
	P2_VERIFICAR(conjunto.contains("world"));
	P2_VERIFICAR(!conjunto.contains("foo"));
	P2_VERIFICAR(conjunto.index_of("hello") >= 0);
	P2_VERIFICAR(conjunto.index_of("foo") == -1);

	bool duplicado = false;
	try { conjunto.add(p2::string("hello")); }
	catch (p2::excepcion_conj error) { duplicado = error == p2::excepcion_conj::valor_duplicado; }
	P2_VERIFICAR(duplicado);
	P2_VERIFICAR(conjunto.len() == 2);

	conjunto.remove("hello");
	P2_VERIFICAR(conjunto.len() == 1);
	P2_VERIFICAR(!conjunto.contains("hello"));
	P2_VERIFICAR(conjunto.contains("world"));
	P2_VERIFICAR(conjunto.index_of("world") == 0);

	conjunto.clear();
	P2_VERIFICAR(conjunto.len() == 0);
	P2_VERIFICAR(!conjunto.contains("world"));
	P2_VERIFICAR(conjunto.index_of("world") == -1);

	p2::conj<int, HashConjuntoColision> colisiones;
	colisiones.add(10);
	colisiones.add(20);
	P2_VERIFICAR(colisiones.len() == 2);
	P2_VERIFICAR(colisiones.contains(10));
	P2_VERIFICAR(colisiones.contains(20));
	P2_VERIFICAR(colisiones.index_of(10) != colisiones.index_of(20));

	duplicado = false;
	try { colisiones.add(10); }
	catch (p2::excepcion_conj error) { duplicado = error == p2::excepcion_conj::valor_duplicado; }
	P2_VERIFICAR(duplicado);

	colisiones.remove(20);
	P2_VERIFICAR(colisiones.len() == 1);
	P2_VERIFICAR(colisiones.contains(10));
	P2_VERIFICAR(!colisiones.contains(20));

	bool inexistente = false;
	try { colisiones.remove(99); }
	catch (p2::excepcion_conj error) { inexistente = error == p2::excepcion_conj::valor_inexistente; }
	P2_VERIFICAR(inexistente);

	bool indiceInvalido = false;
	try { colisiones.at(99); }
	catch (p2::excepcion_conj error) { indiceInvalido = error == p2::excepcion_conj::indice_fuera_de_rango; }
	P2_VERIFICAR(indiceInvalido);

	p2::conj<const char*> cadenas;
	const char* primera = "cadena";
	char segunda[] = "cadena";
	cadenas.add(primera);
	P2_VERIFICAR(cadenas.contains(segunda));
	duplicado = false;
	try { cadenas.add(segunda); }
	catch (p2::excepcion_conj error) { duplicado = error == p2::excepcion_conj::valor_duplicado; }
	P2_VERIFICAR(duplicado);

	p2::conj<float> flotantes;
	flotantes.add(0.0f);
	P2_VERIFICAR(flotantes.contains(-0.0f));

	{
		ElementoConjunto primeroObjeto;
		ElementoConjunto segundoObjeto;
		primeroObjeto.num = 10;
		segundoObjeto.num = 20;
		p2::conj<ElementoConjunto, HashElementoConjunto> objetos;
		P2_VERIFICAR(instancias_conjunto == 2);
		objetos.add(primeroObjeto);
		objetos.add(segundoObjeto);
		P2_VERIFICAR(instancias_conjunto == 4);
		P2_VERIFICAR(objetos.len() == 2);

		p2::conj<ElementoConjunto, HashElementoConjunto> copia(objetos);
		P2_VERIFICAR(instancias_conjunto == 6);
		copia.clear();
		P2_VERIFICAR(instancias_conjunto == 4);

		objetos.remove_at(0);
		P2_VERIFICAR(instancias_conjunto == 3);
	}

	P2_VERIFICAR(instancias_conjunto == 0);

	{
		p2::conj<int> desordenado;
		desordenado.add_unsorted(10);
		desordenado.add_unsorted(5);
		P2_VERIFICAR(desordenado.len() == 2);
		P2_VERIFICAR(desordenado.at(0).hash() == 10);
		P2_VERIFICAR(desordenado.contains(5));
		desordenado.sort();
		P2_VERIFICAR(desordenado.at(0).hash() == 5);
		P2_VERIFICAR(desordenado.index_of(10) >= 0);
	}

	p2::conjunto<int> aliasConjunto;
	aliasConjunto.add(42);
	P2_VERIFICAR(aliasConjunto.contains(42));

	p2::conj<int> copiaConjunto;
	copiaConjunto.add(1);
	copiaConjunto.add(2);
	p2::conj<int> duplicadoConjunto = copiaConjunto;
	P2_VERIFICAR(duplicadoConjunto.len() == 2);
	p2::conj<int> movido = std::move(duplicadoConjunto);
	P2_VERIFICAR(movido.len() == 2);
	P2_VERIFICAR(duplicadoConjunto.empty());

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2conj: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
