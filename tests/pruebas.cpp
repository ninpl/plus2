#include <cstdio>

bool prueba_string();
bool prueba_lista();
bool prueba_dicc();
bool prueba_ref();
bool prueba_func();
bool prueba_archivo();
bool prueba_buffer();
bool prueba_tablahash();
bool prueba_conj();
bool prueba_ruta();
bool prueba_test();

int main()
{
	bool correcto = true;

	if (prueba_string()) std::puts("[OK] p2string");
	else { std::puts("[ERROR] p2string"); correcto = false; }

	if (prueba_lista()) std::puts("[OK] p2lista");
	else { std::puts("[ERROR] p2lista"); correcto = false; }

	if (prueba_dicc()) std::puts("[OK] p2dicc");
	else { std::puts("[ERROR] p2dicc"); correcto = false; }

	if (prueba_ref()) std::puts("[OK] p2ref");
	else { std::puts("[ERROR] p2ref"); correcto = false; }

	if (prueba_func()) std::puts("[OK] p2func");
	else { std::puts("[ERROR] p2func"); correcto = false; }

	if (prueba_archivo()) std::puts("[OK] p2archivo");
	else { std::puts("[ERROR] p2archivo"); correcto = false; }

	if (prueba_buffer()) std::puts("[OK] p2buffer");
	else { std::puts("[ERROR] p2buffer"); correcto = false; }

	if (prueba_tablahash()) std::puts("[OK] p2tablahash");
	else { std::puts("[ERROR] p2tablahash"); correcto = false; }

	if (prueba_conj()) std::puts("[OK] p2conj");
	else { std::puts("[ERROR] p2conj"); correcto = false; }

	if (prueba_ruta()) std::puts("[OK] p2ruta");
	else { std::puts("[ERROR] p2ruta"); correcto = false; }

	if (prueba_test()) std::puts("[OK] p2test");
	else { std::puts("[ERROR] p2test"); correcto = false; }

	return correcto ? 0 : 1;
}
