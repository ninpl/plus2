#include <cstdio>
#include <utility>
#include "p2string.h"

bool prueba_string()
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

	p2::string vacia;
	P2_VERIFICAR(vacia.is_null());
	P2_VERIFICAR(vacia.len() == 0);
	P2_VERIFICAR(vacia.c_str() != nullptr);
	P2_VERIFICAR(vacia == "");
	P2_VERIFICAR(vacia == nullptr);

	vacia = "";
	P2_VERIFICAR(!vacia.is_null());
	P2_VERIFICAR(vacia.len() == 0);

	p2::string texto = "Hola";
	P2_VERIFICAR(texto == "Hola");
	P2_VERIFICAR(texto.len() == 4);
	P2_VERIFICAR(texto.indexof('l') == 2);
	P2_VERIFICAR(texto.lastindexof('l') == 2);
	P2_VERIFICAR(texto.indexof("la") == 2);
	P2_VERIFICAR(texto.lastindexof("l") == 2);
	P2_VERIFICAR(texto.contains("ol"));
	P2_VERIFICAR(texto.contains_nocase("HOLA"));
	P2_VERIFICAR(texto.startswith("Ho"));
	P2_VERIFICAR(texto.endswith("la"));
	P2_VERIFICAR(texto.substr(1, 2) == "ol");
	P2_VERIFICAR(texto.substr(-2) == "la");

	texto += ", mundo";
	P2_VERIFICAR(texto == "Hola, mundo");
	texto.insert(" querido", 4);
	P2_VERIFICAR(texto == "Hola querido, mundo");
	texto.remove(4, 8);
	P2_VERIFICAR(texto == "Hola, mundo");

	p2::string duplicada = "eco";
	duplicada += duplicada;
	P2_VERIFICAR(duplicada == "ecoeco");

	P2_VERIFICAR(texto.replace(',', ';') == "Hola; mundo");
	P2_VERIFICAR(texto.replace("mundo", "Plus2") == "Hola, Plus2");
	P2_VERIFICAR(texto.replace("aeiou", '*') == "H*l*, m*nd*");

	P2_VERIFICAR(p2::string("  texto \t").trim() == "texto");
	P2_VERIFICAR(p2::string("Hola").tolower() == "hola");
	P2_VERIFICAR(p2::string("hola").toupper() == "HOLA");

	p2::string numero = "42";
	P2_VERIFICAR(numero.as_int() == 42);
	P2_VERIFICAR(p2::string("12.5").as_float() == 12.5f);
	P2_VERIFICAR(p2::string("true").as_bool());
	P2_VERIFICAR(!p2::string("false").as_bool());

	p2::string formato;
	formato.setf("valor=%d", 42);
	P2_VERIFICAR(formato == "valor=42");
	formato.appendf(" / %.1f", 3.5);
	P2_VERIFICAR(formato == "valor=42 / 3.5");

	p2::string autoformato = "inicio";
	autoformato.appendf("-%s", autoformato.c_str());
	P2_VERIFICAR(autoformato == "inicio-inicio");
	P2_VERIFICAR(p2::strprintf("id-%d", 7) == "id-7");

	p2::stringsplit partes("a;b;c;", ";");
	P2_VERIFICAR(partes.len() == 4);
	P2_VERIFICAR(partes[0] == "a");
	P2_VERIFICAR(partes[3] == "");

	p2::stringsplit copiaPartes(partes);
	P2_VERIFICAR(copiaPartes.len() == 4);
	P2_VERIFICAR(copiaPartes[2] == "c");

	p2::stringsplit asignada("uno", ";");
	asignada = partes;
	P2_VERIFICAR(asignada.len() == 4);
	P2_VERIFICAR(asignada[1] == "b");

	p2::stringsplit movida(std::move(copiaPartes));
	P2_VERIFICAR(copiaPartes.len() == 0);
	P2_VERIFICAR(movida.len() == 4);
	P2_VERIFICAR(movida[3] == "");

	p2::stringsplit limitada("uno dos tres", " ", 2);
	P2_VERIFICAR(limitada.len() == 2);
	P2_VERIFICAR(limitada[1] == "dos tres");

	p2::stringsplit argumentos("uno \"dos tres\" cuatro\\ cinco", true);
	P2_VERIFICAR(argumentos.len() == 3);
	P2_VERIFICAR(argumentos[1] == "dos tres");
	P2_VERIFICAR(argumentos[2] == "cuatro cinco");

	p2::stringview vista(texto);
	P2_VERIFICAR(vista.len() == texto.len());
	P2_VERIFICAR(vista == "Hola, mundo");
	P2_VERIFICAR(p2::string(vista.c_str(), vista.len()) == texto);

	p2::string izquierda = "Hola";
	p2::string derecha = " Plus2";
	P2_VERIFICAR((izquierda + derecha) == "Hola Plus2");
	P2_VERIFICAR(("Hola" + derecha) == "Hola Plus2");

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2string: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
