#include <cstdio>

bool prueba_string();

int main()
{
	const bool cadenaCorrecta = prueba_string();
	std::puts(cadenaCorrecta ? "[OK] p2string" : "[ERROR] p2string");
	return cadenaCorrecta ? 0 : 1;
}
