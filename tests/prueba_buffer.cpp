#include <cstdio>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <cstring>
#include "p2buffer.h"

bool prueba_buffer()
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

	p2::buffer_circular buffer(5);
	P2_VERIFICAR(buffer.size() == 0);
	P2_VERIFICAR(buffer.capacity() == 5);
	P2_VERIFICAR(buffer.empty());

	buffer.push(1);
	P2_VERIFICAR(buffer.size() == 1);
	buffer.push(2);
	buffer.push(3);
	P2_VERIFICAR(buffer.size() == 3);
	P2_VERIFICAR(buffer.tell_head() == 3);
	P2_VERIFICAR(buffer.tell_tail() == 0);

	P2_VERIFICAR(buffer.take() == 1);
	P2_VERIFICAR(buffer.size() == 2);
	P2_VERIFICAR(buffer.take() == 2);
	P2_VERIFICAR(buffer.size() == 1);
	P2_VERIFICAR(buffer.take() == 3);
	P2_VERIFICAR(buffer.size() == 0);
	P2_VERIFICAR(buffer.tell_head() == 3);
	P2_VERIFICAR(buffer.tell_tail() == 3);

	const uint8_t cuatro[] = { 1, 2, 3, 4 };
	buffer.push(cuatro, sizeof(cuatro));
	P2_VERIFICAR(buffer.size() == 4);
	P2_VERIFICAR(buffer.tell_head() == 2);
	uint8_t salida[4] = {};
	buffer.peek(salida, sizeof(salida));
	P2_VERIFICAR(salida[0] == 1 && salida[1] == 2 && salida[2] == 3 && salida[3] == 4);
	std::memset(salida, 0, sizeof(salida));
	buffer.take(salida, sizeof(salida));
	P2_VERIFICAR(buffer.size() == 0);
	P2_VERIFICAR(buffer.tell_tail() == buffer.tell_head());
	P2_VERIFICAR(salida[0] == 1 && salida[1] == 2 && salida[2] == 3 && salida[3] == 4);

	buffer.push(123);
	P2_VERIFICAR(buffer.peek() == 123);
	P2_VERIFICAR(buffer.take() == 123);

	buffer.push(1);
	buffer.push(2);
	buffer.push(3);
	P2_VERIFICAR(buffer.size() == 3);
	buffer.set_capacity(3);
	P2_VERIFICAR(buffer.size() == 3);
	P2_VERIFICAR(buffer.capacity() == 3);
	P2_VERIFICAR(buffer.tell_head() == 0);
	P2_VERIFICAR(buffer.take() == 1);
	P2_VERIFICAR(buffer.take() == 2);
	P2_VERIFICAR(buffer.take() == 3);
	P2_VERIFICAR(buffer.tell_tail() == 0);

	bool excepcion = false;
	try { buffer.take(); }
	catch (p2::excepcion_buffer error) { excepcion = error == p2::excepcion_buffer::bytes_insuficientes; }
	P2_VERIFICAR(excepcion);

	excepcion = false;
	try { buffer.set_capacity(0); }
	catch (p2::excepcion_buffer error) { excepcion = error == p2::excepcion_buffer::capacidad_invalida; }
	P2_VERIFICAR(excepcion);

	buffer.push(1);
	buffer.push(2);
	buffer.push(3);
	excepcion = false;
	try { buffer.set_capacity(2); }
	catch (p2::excepcion_buffer error) { excepcion = error == p2::excepcion_buffer::nueva_capacidad_insuficiente; }
	P2_VERIFICAR(excepcion);

	p2::buffer_circular origenMovimiento(4);
	origenMovimiento.push(11);
	p2::buffer_circular movido(std::move(origenMovimiento));
	P2_VERIFICAR(movido.size() == 1 && movido.take() == 11);
	P2_VERIFICAR(origenMovimiento.capacity() == 0 && origenMovimiento.size() == 0);
	P2_VERIFICAR(!origenMovimiento.full());
	auto mapaVacioPush = origenMovimiento.push_map(0);
	P2_VERIFICAR(mapaVacioPush.size() == 0);
	mapaVacioPush.write_from(nullptr);
	auto mapaVacioPeek = origenMovimiento.peek_map(0);
	P2_VERIFICAR(mapaVacioPeek.size() == 0);
	auto mapaVacioTake = origenMovimiento.take_map(0);
	P2_VERIFICAR(mapaVacioTake.size() == 0);
	origenMovimiento.ensure_capacity_for_push(3);
	P2_VERIFICAR(origenMovimiento.capacity() >= 3);
	origenMovimiento.push(12);
	P2_VERIFICAR(origenMovimiento.take() == 12);

	p2::buffer_circular destinoMovimiento(2);
	destinoMovimiento.push(90);
	p2::buffer_circular fuenteMovimiento(3);
	fuenteMovimiento.push(91);
	destinoMovimiento = std::move(fuenteMovimiento);
	P2_VERIFICAR(fuenteMovimiento.capacity() == 0);
	P2_VERIFICAR(destinoMovimiento.capacity() == 3 && destinoMovimiento.size() == 1);
	P2_VERIFICAR(destinoMovimiento.take() == 91);

	p2::mapeo_buffer mapaMalformado;
	mapaMalformado.first.size = 1;
	uint8_t byte = 0;
	bool tramoNulo = false;
	try { mapaMalformado.write_from(&byte); }
	catch (const std::invalid_argument&) { tramoNulo = true; }
	P2_VERIFICAR(tramoNulo);
	tramoNulo = false;
	try { mapaMalformado.read_to(&byte); }
	catch (const std::invalid_argument&) { tramoNulo = true; }
	P2_VERIFICAR(tramoNulo);

	mapaMalformado.first.size = (std::numeric_limits<size_t>::max)();
	mapaMalformado.rest.size = 1;
	bool tamanoDesbordado = false;
	try { (void)mapaMalformado.size(); }
	catch (const std::length_error&) { tamanoDesbordado = true; }
	P2_VERIFICAR(tamanoDesbordado);

	p2::buffer_circular crecimiento(10);
	crecimiento.ensure_capacity_for_push(10);
	P2_VERIFICAR(crecimiento.capacity() >= 10);
	crecimiento.ensure_capacity_for_push(11);
	P2_VERIFICAR(crecimiento.capacity() >= 11);
	crecimiento.ensure_capacity_for_push(15);
	P2_VERIFICAR(crecimiento.capacity() >= 15);
	crecimiento.ensure_capacity(30);
	P2_VERIFICAR(crecimiento.capacity() >= 30);

	p2::buffer_circular mapas(3);
	int cantidadTramos = 0;
	for (const auto& tramo : mapas.push_map(1)) {
		tramo.buffer[0] = 1;
		P2_VERIFICAR(tramo.size == 1);
		++cantidadTramos;
	}
	P2_VERIFICAR(cantidadTramos == 1);
	P2_VERIFICAR(mapas.take() == 1);
	P2_VERIFICAR(mapas.tell_head() == 1);

	auto mapa = mapas.push_map(3);
	P2_VERIFICAR(mapa.first.size == 2);
	P2_VERIFICAR(mapa.rest.size == 1);
	uint8_t origen[] = { 7, 8, 9 };
	mapa.write_from(origen);
	cantidadTramos = 0;
	for (const auto& tramo : mapa) {
		P2_VERIFICAR(tramo.size > 0);
		++cantidadTramos;
	}
	P2_VERIFICAR(cantidadTramos == 2);

	mapa = mapas.take_map(3);
	P2_VERIFICAR(mapa.first.size == 2);
	P2_VERIFICAR(mapa.rest.size == 1);
	uint8_t destino[3] = {};
	mapa.read_to(destino);
	P2_VERIFICAR(destino[0] == 7 && destino[1] == 8 && destino[2] == 9);

	cantidadTramos = 0;
	for (const auto& tramo : mapas.peek_map(0)) {
		P2_VERIFICAR(tramo.size == 0);
		++cantidadTramos;
	}
	P2_VERIFICAR(cantidadTramos == 1);

	p2::buffer_circular_tipado<uint32_t> numeros(5);
	P2_VERIFICAR(numeros.size() == 0);
	numeros.push(1);
	P2_VERIFICAR(numeros.size() == 1);
	numeros.push(2);
	numeros.push(3);
	P2_VERIFICAR(numeros.size() == 3);
	P2_VERIFICAR(numeros.tell_head() == 3);
	P2_VERIFICAR(numeros.tell_tail() == 0);
	P2_VERIFICAR(numeros.take() == 1);
	P2_VERIFICAR(numeros.take() == 2);
	P2_VERIFICAR(numeros.take() == 3);
	P2_VERIFICAR(numeros.size() == 0);
	P2_VERIFICAR(numeros.tell_head() == 3);
	P2_VERIFICAR(numeros.tell_tail() == 3);

	const uint32_t numCuatro[] = { 1, 2, 3, 4 };
	numeros.push(numCuatro, 4);
	P2_VERIFICAR(numeros.size() == 4);
	P2_VERIFICAR(numeros.tell_head() == 2);
	uint32_t numSalida[4] = {};
	numeros.peek(numSalida, 4);
	P2_VERIFICAR(numSalida[0] == 1 && numSalida[1] == 2 && numSalida[2] == 3 && numSalida[3] == 4);
	std::memset(numSalida, 0, sizeof(numSalida));
	numeros.take(numSalida, 4);
	P2_VERIFICAR(numSalida[0] == 1 && numSalida[1] == 2 && numSalida[2] == 3 && numSalida[3] == 4);

	numeros.push(123);
	P2_VERIFICAR(numeros.peek() == 123);
	P2_VERIFICAR(numeros.take() == 123);

#undef P2_VERIFICAR

	correcto = fallidas == 0;
	std::printf("[INFO] p2buffer: %d comprobaciones, %d fallidas.\n", total, fallidas);
	return correcto;
}
