#include <cstdio>
#include <type_traits>
#include <utility>
#include <utility>
#include "p2dicc.h"
#include "p2string.h"

namespace
{
	struct ClaveSoloIgual
	{
		int valor;
		bool operator==(const ClaveSoloIgual& otra) const { return valor == otra.valor; }
	};

	int instancias_elemento_dicc = 0;

	struct ElementoDicc
	{
		int valor;

		ElementoDicc() : valor(0) { ++instancias_elemento_dicc; }
		ElementoDicc(const ElementoDicc& otro) : valor(otro.valor) { ++instancias_elemento_dicc; }
		ElementoDicc(ElementoDicc&& otro) noexcept : valor(otro.valor) { otro.valor = -1; ++instancias_elemento_dicc; }
		~ElementoDicc() { --instancias_elemento_dicc; }

		ElementoDicc& operator=(const ElementoDicc& otro) { valor = otro.valor; return *this; }
		ElementoDicc& operator=(ElementoDicc&& otro) noexcept { valor = otro.valor; otro.valor = -1; return *this; }
		bool operator==(const ElementoDicc& otro) const { return valor == otro.valor; }
	};

	int comparar_pares(const p2::par_dicc<int, int>& izquierda, const p2::par_dicc<int, int>& derecha)
	{
		return (izquierda.key() > derecha.key()) - (izquierda.key() < derecha.key());
	}
}

static_assert(std::is_const_v<std::remove_reference_t<decltype(std::declval<p2::par_dicc<int, int>&>().key())>>,
	"Las claves de p2::dicc deben ser inmutables una vez insertadas");
static_assert(!std::is_assignable_v<p2::par_dicc<int, int>&, const p2::par_dicc<int, int>&>,
	"No debe poder reemplazarse un par completo y modificar su clave");
static_assert(!std::is_assignable_v<p2::par_dicc<int, int>&, p2::par_dicc<int, int>&&>,
	"No debe poder moverse un par completo y modificar su clave");
static_assert(std::is_assignable_v<decltype(std::declval<p2::par_dicc<int, int>&>().value()), int>,
	"El valor del par debe seguir siendo modificable");

bool prueba_dicc()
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

	p2::dicc<p2::string, p2::string> textos;
	textos["foo"] = "FOO";
	textos["bar"] = "BAR";
	P2_VERIFICAR(textos.len() == 2);
	P2_VERIFICAR(textos["foo"] == "FOO");
	P2_VERIFICAR(textos["bar"] == "BAR");
	P2_VERIFICAR(textos.contains_key("foo"));
	P2_VERIFICAR(!textos.contains_key("missing"));
	P2_VERIFICAR(textos.contains_value("BAR"));

	for (auto& par : textos) par.value() = "FUBAR";
	P2_VERIFICAR(textos["foo"] == "FUBAR");
	P2_VERIFICAR(textos["bar"] == "FUBAR");

	textos.remove("foo");
	P2_VERIFICAR(textos.index_of("bar") == 0);
	P2_VERIFICAR(textos.index_of("foo") == -1);
	textos.clear();
	P2_VERIFICAR(textos.len() == 0);
	P2_VERIFICAR(textos.empty());

	p2::dicc<int, int> valores;
	valores.add(10).value() = 20;
	valores.add(20, 40);
	P2_VERIFICAR(valores.len() == 2);
	P2_VERIFICAR(valores[10] == 20);
	P2_VERIFICAR(valores[20] == 40);
	P2_VERIFICAR(valores.get_pair(10).key() == 10);
	P2_VERIFICAR(valores.get_pair_at(1).value() == 40);

	bool duplicada = false;
	try { valores.add(10, 99); }
	catch (p2::excepcion_dicc error) { duplicada = error == p2::excepcion_dicc::clave_duplicada; }
	P2_VERIFICAR(duplicada);

	bool duplicadaEnInicializador = false;
	try { p2::dicc<int, int> duplicadas = { { 1, 10 }, { 1, 20 } }; }
	catch (p2::excepcion_dicc error) { duplicadaEnInicializador = error == p2::excepcion_dicc::clave_duplicada; }
	P2_VERIFICAR(duplicadaEnInicializador);

	valores.set(10, 25);
	P2_VERIFICAR(valores[10] == 25);
	P2_VERIFICAR(valores.get_pair(10).key() == 10);
	valores.set(30, 60);
	P2_VERIFICAR(valores[30] == 60);
	P2_VERIFICAR(valores.len() == 3);

	p2::par_dicc<int, int>* inicioValores = &valores.get_pair_at(0);
	valores.remove_at(1);
	P2_VERIFICAR(valores.len() == 2);
	P2_VERIFICAR(&valores.get_pair_at(0) == inicioValores);
	P2_VERIFICAR(!valores.contains_key(20));
	P2_VERIFICAR(valores.contains_key(30));

	bool claveInexistente = false;
	try { valores.remove(999); }
	catch (p2::excepcion_dicc error) { claveInexistente = error == p2::excepcion_dicc::clave_inexistente; }
	P2_VERIFICAR(claveInexistente);

	bool indiceInvalido = false;
	try { valores.get_pair_at(99); }
	catch (p2::excepcion_dicc error) { indiceInvalido = error == p2::excepcion_dicc::indice_fuera_de_rango; }
	P2_VERIFICAR(indiceInvalido);

	const p2::dicc<int, int>& constValores = valores;
	P2_VERIFICAR(constValores[10] == 25);
	bool claveConstanteInexistente = false;
	try { (void)constValores[999]; }
	catch (p2::excepcion_dicc error) { claveConstanteInexistente = error == p2::excepcion_dicc::clave_inexistente; }
	P2_VERIFICAR(claveConstanteInexistente);

	p2::dicc<int, int> inicializado = { { 3, 30 }, { 1, 10 }, { 2, 20 } };
	P2_VERIFICAR(inicializado.len() == 3);
	inicializado.sort(comparar_pares);
	P2_VERIFICAR(inicializado.get_pair_at(0).key() == 1);
	P2_VERIFICAR(inicializado.get_pair_at(2).key() == 3);
	P2_VERIFICAR(inicializado[1] == 10);
	P2_VERIFICAR(inicializado[2] == 20);
	P2_VERIFICAR(inicializado[3] == 30);

	p2::dicc<int, int> copia(inicializado);
	P2_VERIFICAR(copia.len() == 3);
	P2_VERIFICAR(copia[2] == 20);
	copia.clear();
	P2_VERIFICAR(copia.empty());
	copia = inicializado;
	P2_VERIFICAR(copia.len() == 3);

	p2::dicc<int, int> movido(std::move(copia));
	P2_VERIFICAR(copia.empty());
	P2_VERIFICAR(movido.len() == 3);
	P2_VERIFICAR(movido[3] == 30);

	int elementosIterados = 0;
	for (const auto& par : inicializado) elementosIterados += par.value();
	P2_VERIFICAR(elementosIterados == 60);

	{
		p2::dicc<int, ElementoDicc> objetos;
		objetos.add(10).value().valor = 100;
		P2_VERIFICAR(instancias_elemento_dicc == 1);
		p2::dicc<int, ElementoDicc> duplicados(objetos);
		P2_VERIFICAR(instancias_elemento_dicc == 2);
		duplicados.remove_at(0);
		P2_VERIFICAR(instancias_elemento_dicc == 1);
		objetos.clear();
		P2_VERIFICAR(instancias_elemento_dicc == 0);
	}

	P2_VERIFICAR(instancias_elemento_dicc == 0);

	p2::dicc<ClaveSoloIgual, int> clavesSoloIgual;
	clavesSoloIgual.add(ClaveSoloIgual{ 7 }, 70);
	P2_VERIFICAR(clavesSoloIgual.index_of(ClaveSoloIgual{ 7 }) == 0);
	P2_VERIFICAR(clavesSoloIgual.contains_key(ClaveSoloIgual{ 7 }));

	p2::dicc<int, int> asignacionSegura = { { 1, 10 }, { 2, 20 } };
	p2::par_dicc<int, int>* direccionEntrada = &asignacionSegura.get_pair_at(0);
	asignacionSegura.remove_at(0);
	P2_VERIFICAR(&asignacionSegura.get_pair_at(0) == direccionEntrada);
	P2_VERIFICAR(asignacionSegura.get_pair_at(0).key() == 2);
	P2_VERIFICAR(asignacionSegura.get_pair_at(0).value() == 20);

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2dicc: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
