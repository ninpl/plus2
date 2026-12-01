#include <cstdio>

bool prueba_string();
bool prueba_lista();

int main()
{
	bool correcto = true;

	if (prueba_string()) std::puts("[OK] p2string");
	else { std::puts("[ERROR] p2string"); correcto = false; }

	if (prueba_lista()) std::puts("[OK] p2lista");
	else { std::puts("[ERROR] p2lista"); correcto = false; }

	return correcto ? 0 : 1;
}
