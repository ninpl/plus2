#include <cstdio>
#include <cstdint>
#include <utility>
#include <type_traits>
#include "p2string.h"
#include "p2tablahash.h"

namespace
{
	struct HashColision
	{
		static uint64_t hash(int) { return 7; }
	};

	int instancias_foo_tablahash = 0;

	struct FooTablaHash
	{
		int num;

		FooTablaHash() : num(0) { ++instancias_foo_tablahash; }
		FooTablaHash(const FooTablaHash& otro) : num(otro.num) { ++instancias_foo_tablahash; }
		FooTablaHash(FooTablaHash&& otro) noexcept : num(otro.num) { otro.num = -1; ++instancias_foo_tablahash; }
		~FooTablaHash() { --instancias_foo_tablahash; }

		FooTablaHash& operator=(const FooTablaHash& otro) { num = otro.num; return *this; }
		FooTablaHash& operator=(FooTablaHash&& otro) noexcept { num = otro.num; otro.num = -1; return *this; }
	};
}

using entrada_prueba_tablahash = p2::tabla_hash<int, int>::entry;
static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<entrada_prueba_tablahash&>().key())>>,
	"Las claves de p2::tabla_hash deben ser inmutables");
static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<entrada_prueba_tablahash&>().hash())>>,
	"Los hashes de p2::tabla_hash deben ser inmutables");
static_assert(!std::is_const_v<std::remove_reference_t<decltype(std::declval<entrada_prueba_tablahash&>().value())>>,
	"Los valores de p2::tabla_hash deben poder modificarse");
static_assert(!std::is_assignable_v<entrada_prueba_tablahash&, const entrada_prueba_tablahash&>,
	"No debe poder reemplazarse una entrada completa y modificar clave/hash");
static_assert(!std::is_assignable_v<entrada_prueba_tablahash&, entrada_prueba_tablahash&&>,
	"No debe poder moverse una entrada completa y modificar clave/hash");

bool prueba_tablahash()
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

	p2::tabla_hash<p2::string, p2::string> tabla;
	P2_VERIFICAR(tabla.len() == 0);
	P2_VERIFICAR(tabla.empty());
	P2_VERIFICAR(tabla.index_of("foo") == -1);

	tabla["foo"] = "FOO";
	tabla["bar"] = "BAR";
	P2_VERIFICAR(tabla.len() == 2);
	P2_VERIFICAR(tabla.index_of("foo") >= 0);
	P2_VERIFICAR(tabla["foo"] == "FOO");
	P2_VERIFICAR(tabla["bar"] == "BAR");
	P2_VERIFICAR(tabla.contains("foo"));
	P2_VERIFICAR(!tabla.contains("missing"));

	p2::string valor;
	P2_VERIFICAR(tabla.get("bar", valor));
	P2_VERIFICAR(valor == "BAR");
	P2_VERIFICAR(!tabla.get("missing", valor));

	bool duplicada = false;
	try { tabla.add(p2::string("bar")); }
	catch (p2::excepcion_tablahash error) { duplicada = error == p2::excepcion_tablahash::clave_duplicada; }
	P2_VERIFICAR(duplicada);
	P2_VERIFICAR(tabla.len() == 2);

	for (auto& par : tabla) par.value() = "FUBAR";
	P2_VERIFICAR(tabla["foo"] == "FUBAR");
	P2_VERIFICAR(tabla["bar"] == "FUBAR");

	tabla.remove("foo");
	P2_VERIFICAR(tabla.index_of("bar") >= 0);
	P2_VERIFICAR(tabla.index_of("foo") == -1);
	tabla.clear();
	P2_VERIFICAR(tabla.len() == 0);
	P2_VERIFICAR(tabla.empty());

	p2::tabla_hash<const char*, int64_t> cadenas;
	cadenas.set("id", 0);
	cadenas.set("name", 1);
	char claveId[] = "id";
	P2_VERIFICAR(cadenas.contains(claveId));
	P2_VERIFICAR(cadenas[claveId] == 0);
	P2_VERIFICAR(cadenas["name"] == 1);

	p2::tabla_hash<int, int> insercionOrdenada;
	insercionOrdenada.add(10, 100);
	insercionOrdenada.add(2, 20);
	insercionOrdenada.add(5, 50);
	P2_VERIFICAR(insercionOrdenada.at(0).key() == 2);
	P2_VERIFICAR(insercionOrdenada.at(1).key() == 5);
	P2_VERIFICAR(insercionOrdenada.at(2).key() == 10);
	P2_VERIFICAR(insercionOrdenada[2] == 20);
	P2_VERIFICAR(insercionOrdenada[5] == 50);
	P2_VERIFICAR(insercionOrdenada[10] == 100);

	p2::tabla_hash<int, int> aliasSinOrden;
	aliasSinOrden.add_unsorted(5, 50);
	aliasSinOrden.add_unsorted(aliasSinOrden.at(0).key(), aliasSinOrden.at(0).value());
	P2_VERIFICAR(aliasSinOrden.len() == 2);
	P2_VERIFICAR(aliasSinOrden.at(1).key() == 5 && aliasSinOrden.at(1).value() == 50);

	p2::tabla_hash<int, int> aliasSoloClave;
	aliasSoloClave.add_unsorted(3, 30);
	aliasSoloClave.add_unsorted(aliasSoloClave.at(0).key());
	P2_VERIFICAR(aliasSoloClave.len() == 2);
	P2_VERIFICAR(aliasSoloClave.at(1).key() == 3);

	p2::tabla_hash<int, int> aliasOrdenado;
	aliasOrdenado.add_unsorted(5, 50);
	aliasOrdenado.add_unsorted(3, 30);
	aliasOrdenado.add(1, aliasOrdenado.at(0).value());
	P2_VERIFICAR(aliasOrdenado[1] == 50);

	p2::tabla_hash<int, int> aliasClaveOrden;
	aliasClaveOrden.add_unsorted(5, 50);
	aliasClaveOrden.add_unsorted(3, 30);
	bool claveDuplicadaAlias = false;
	try { aliasClaveOrden.add(aliasClaveOrden.at(0).key(), 77); }
	catch (p2::excepcion_tablahash) { claveDuplicadaAlias = true; }
	P2_VERIFICAR(claveDuplicadaAlias);
	P2_VERIFICAR(aliasClaveOrden.len() == 2);

	p2::tabla_hash<int, int, HashColision> colisiones;
	colisiones.add(10) = 100;
	colisiones.add(20) = 200;
	P2_VERIFICAR(colisiones.len() == 2);
	P2_VERIFICAR(colisiones[10] == 100);
	P2_VERIFICAR(colisiones[20] == 200);
	P2_VERIFICAR(colisiones.index_of(10) != colisiones.index_of(20));

	duplicada = false;
	try { colisiones.add(10); }
	catch (p2::excepcion_tablahash error) { duplicada = error == p2::excepcion_tablahash::clave_duplicada; }
	P2_VERIFICAR(duplicada);

	colisiones.set(20, 250);
	P2_VERIFICAR(colisiones[20] == 250);
	colisiones.remove(10);
	P2_VERIFICAR(!colisiones.contains(10));
	P2_VERIFICAR(colisiones[20] == 250);

	bool claveInexistente = false;
	try { colisiones.remove(999); }
	catch (p2::excepcion_tablahash error) { claveInexistente = error == p2::excepcion_tablahash::clave_inexistente; }
	P2_VERIFICAR(claveInexistente);

	bool indiceInvalido = false;
	try { colisiones.at(99); }
	catch (p2::excepcion_tablahash error) { indiceInvalido = error == p2::excepcion_tablahash::indice_fuera_de_rango; }
	P2_VERIFICAR(indiceInvalido);

	p2::tabla_hash<float, int> flotantes;
	flotantes[0.0f] = 10;
	P2_VERIFICAR(flotantes[-0.0f] == 10);

	{
		p2::tabla_hash<int, FooTablaHash> objetos;
		P2_VERIFICAR(instancias_foo_tablahash == 0);
		objetos.add(10).num = 20;
		P2_VERIFICAR(instancias_foo_tablahash == 1);
		objetos.add(20).num = 40;
		P2_VERIFICAR(instancias_foo_tablahash == 2);
		P2_VERIFICAR(objetos[10].num == 20);
		P2_VERIFICAR(objetos[20].num == 40);

		p2::tabla_hash<int, FooTablaHash> copia(objetos);
		P2_VERIFICAR(instancias_foo_tablahash == 4);
		copia.clear();
		P2_VERIFICAR(instancias_foo_tablahash == 2);

		objetos.remove_at(0);
		P2_VERIFICAR(instancias_foo_tablahash == 1);
	}

	P2_VERIFICAR(instancias_foo_tablahash == 0);

	{
		p2::tabla_hash<int, FooTablaHash> desordenada;
		desordenada.add_unsorted(10).num = 20;
		desordenada.add_unsorted(5).num = 40;
		P2_VERIFICAR(desordenada.len() == 2);
		P2_VERIFICAR(desordenada.at(0).hash() == 10);
		P2_VERIFICAR(desordenada.index_of(5) >= 0);
		desordenada.sort();
		P2_VERIFICAR(desordenada.at(0).hash() == 5);
		P2_VERIFICAR(desordenada.index_of(10) >= 0);
	}

	P2_VERIFICAR(instancias_foo_tablahash == 0);

	p2::tabla_hash<int, int> eliminacionEnSitio;
	eliminacionEnSitio.add(1, 10);
	eliminacionEnSitio.add(2, 20);
	eliminacionEnSitio.add(3, 30);
	auto* direccionEntrada = &eliminacionEnSitio.at(0);
	eliminacionEnSitio.remove_at(1);
	P2_VERIFICAR(&eliminacionEnSitio.at(0) == direccionEntrada);
	P2_VERIFICAR(eliminacionEnSitio.at(1).key() == 3);

	p2::tabla_hash<int, int> copiaTabla;
	copiaTabla.add(1, 10);
	copiaTabla.add(2, 20);
	p2::tabla_hash<int, int> copiada = copiaTabla;
	P2_VERIFICAR(copiada.len() == 2);
	P2_VERIFICAR(copiada[2] == 20);
	p2::tabla_hash<int, int> asignacionCopia;
	asignacionCopia.add(99, 99);
	asignacionCopia = copiaTabla;
	P2_VERIFICAR(asignacionCopia.len() == 2);
	P2_VERIFICAR(asignacionCopia[1] == 10);
	p2::tabla_hash<int, int> movida = std::move(copiada);
	P2_VERIFICAR(movida.len() == 2);
	P2_VERIFICAR(copiada.empty());
	p2::tabla_hash<int, int> asignacionMovimiento;
	asignacionMovimiento.add(99, 99);
	asignacionMovimiento = std::move(asignacionCopia);
	P2_VERIFICAR(asignacionMovimiento.len() == 2);
	P2_VERIFICAR(asignacionMovimiento[2] == 20);
	P2_VERIFICAR(asignacionCopia.empty());

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2tablahash: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
