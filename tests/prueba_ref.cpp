#include <cstdio>
#include <utility>
#include "p2ref.h"

namespace
{
	int instancias_foo = 0;

	struct Foo
	{
		int num;
		Foo() : num(0) { ++instancias_foo; }
		~Foo() { --instancias_foo; }
	};
}

bool prueba_ref()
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

	P2_VERIFICAR(instancias_foo == 0);

	{
		p2::ref<Foo> referencia;
		P2_VERIFICAR(referencia.ptr() == nullptr);
		P2_VERIFICAR(referencia.count() == 0);
		P2_VERIFICAR(!referencia);
		P2_VERIFICAR(referencia == nullptr);

		referencia = new Foo;
		P2_VERIFICAR(referencia->num == 0);
		P2_VERIFICAR(instancias_foo == 1);
		P2_VERIFICAR(referencia.count() == 1);
		P2_VERIFICAR(referencia.unique());

		referencia->num = 25;
		P2_VERIFICAR((*referencia).num == 25);

		{
			p2::ref<Foo> copia = referencia;
			P2_VERIFICAR(referencia.count() == 2);
			P2_VERIFICAR(copia.count() == 2);
			P2_VERIFICAR(referencia.ptr() == copia.ptr());
			P2_VERIFICAR(copia->num == 25);
			P2_VERIFICAR(instancias_foo == 1);

			copia = nullptr;
			P2_VERIFICAR(referencia.count() == 1);
			P2_VERIFICAR(copia.ptr() == nullptr);
			P2_VERIFICAR(copia.count() == 0);
		}

		P2_VERIFICAR(referencia.count() == 1);
		P2_VERIFICAR(instancias_foo == 1);

		p2::ref<Foo> asignada;
		asignada = referencia;
		P2_VERIFICAR(referencia.count() == 2);
		p2::ref<Foo>& mismaAsignada = asignada;
		asignada = mismaAsignada;
		P2_VERIFICAR(referencia.count() == 2);
		{
			p2::ref<Foo> aliasMismoControl = referencia;
			P2_VERIFICAR(referencia.count() == 3);
			asignada = aliasMismoControl;
			P2_VERIFICAR(referencia.count() == 3);
		}
		P2_VERIFICAR(referencia.count() == 2);

		p2::ref<Foo> movida(std::move(asignada));
		P2_VERIFICAR(asignada.ptr() == nullptr);
		P2_VERIFICAR(asignada.count() == 0);
		P2_VERIFICAR(movida.ptr() == referencia.ptr());
		P2_VERIFICAR(referencia.count() == 2);

		movida.reset(movida.get());
		P2_VERIFICAR(referencia.count() == 2);
		movida.reset();
		P2_VERIFICAR(referencia.count() == 1);
		P2_VERIFICAR(instancias_foo == 1);

		const p2::ref<Foo>& constante = referencia;
		P2_VERIFICAR(constante.ptr() == referencia.ptr());
		P2_VERIFICAR(constante->num == 25);
		P2_VERIFICAR(constante.use_count() == 1);

		referencia = new Foo;
		P2_VERIFICAR(instancias_foo == 1);
		P2_VERIFICAR(referencia.count() == 1);
		P2_VERIFICAR(referencia->num == 0);

		p2::ref<Foo> copiaAnterior = referencia;
		referencia.reset(new Foo);
		P2_VERIFICAR(instancias_foo == 2);
		P2_VERIFICAR(copiaAnterior.count() == 1 && referencia.count() == 1);
		copiaAnterior.reset();
		P2_VERIFICAR(instancias_foo == 1);
	}

	P2_VERIFICAR(instancias_foo == 0);

	{
		p2::ref<Foo> origen = new Foo;
		p2::ref<Foo> destino;
		destino = std::move(origen);
		P2_VERIFICAR(origen.ptr() == nullptr);
		P2_VERIFICAR(destino.count() == 1);
		P2_VERIFICAR(instancias_foo == 1);
		destino = nullptr;
		P2_VERIFICAR(instancias_foo == 0);
	}

	P2_VERIFICAR(instancias_foo == 0);

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2ref: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
