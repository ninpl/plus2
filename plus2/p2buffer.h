#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace p2
{
	enum class excepcion_buffer
	{
		capacidad_insuficiente,
		bytes_insuficientes,
		nueva_capacidad_insuficiente,
		capacidad_invalida
	};

	/// Representa uno o dos tramos contiguos de memoria dentro de un buffer circular.
	struct mapeo_buffer
	{
		struct tramo
		{
			uint8_t* buffer = nullptr;
			size_t size = 0;
		};

		struct iterador
		{
		private:
			const mapeo_buffer* m_mapeo;
			const tramo* m_tramo;

		public:
			iterador(const mapeo_buffer* mapeo, const tramo* tramoActual) : m_mapeo(mapeo), m_tramo(tramoActual) {}

			bool operator==(const iterador& otro) const { return m_mapeo == otro.m_mapeo && m_tramo == otro.m_tramo; }
			bool operator!=(const iterador& otro) const { return !(*this == otro); }

			iterador& operator++()
			{
				if (m_tramo == &m_mapeo->first && m_mapeo->rest.buffer != nullptr) m_tramo = &m_mapeo->rest;
				else m_tramo = nullptr;
				return *this;
			}

			const tramo& operator*() const { return *m_tramo; }
			const tramo* operator->() const { return m_tramo; }
		};

		tramo first;
		tramo rest;

		iterador begin() const { return iterador(this, &first); }
		iterador end() const { return iterador(this, nullptr); }
		size_t size() const
		{
			if (rest.size > (std::numeric_limits<size_t>::max)() - first.size)
				throw std::length_error("El tamaño del mapeo excede size_t");
			return first.size + rest.size;
		}

		void write_from(const uint8_t* origen) const
		{
			if (size() == 0) return;
			if (origen == nullptr) throw std::invalid_argument("El origen del mapeo no puede ser nulo");
			if ((first.size != 0 && first.buffer == nullptr) || (rest.size != 0 && rest.buffer == nullptr))
				throw std::invalid_argument("El mapeo contiene un tramo nulo con tamaño no nulo");
			if (first.size != 0) std::memcpy(first.buffer, origen, first.size);
			if (rest.size != 0) std::memcpy(rest.buffer, origen + first.size, rest.size);
		}

		void read_to(uint8_t* destino) const
		{
			if (size() == 0) return;
			if (destino == nullptr) throw std::invalid_argument("El destino del mapeo no puede ser nulo");
			if ((first.size != 0 && first.buffer == nullptr) || (rest.size != 0 && rest.buffer == nullptr))
				throw std::invalid_argument("El mapeo contiene un tramo nulo con tamaño no nulo");
			if (first.size != 0) std::memcpy(destino, first.buffer, first.size);
			if (rest.size != 0) std::memcpy(destino + first.size, rest.buffer, rest.size);
		}
	};

	/// Buffer circular de bytes con acceso por bloques y sin desplazamiento de datos al consumir.
	class buffer_circular
	{
	private:
		uint8_t* m_buffer;
		uint8_t* m_bufferEnd;
		size_t m_capacity;
		size_t m_size;
		uint8_t* m_head;
		uint8_t* m_tail;

	public:
		explicit buffer_circular(size_t capacidad)
			: m_buffer(nullptr), m_bufferEnd(nullptr), m_capacity(0), m_size(0), m_head(nullptr), m_tail(nullptr)
		{
			if (capacidad == 0) throw excepcion_buffer::capacidad_invalida;
			m_buffer = static_cast<uint8_t*>(std::malloc(capacidad));
			if (m_buffer == nullptr) throw std::bad_alloc();
			m_bufferEnd = m_buffer + capacidad;
			m_capacity = capacidad;
			m_head = m_tail = m_buffer;
		}

		buffer_circular(const buffer_circular&) = delete;
		buffer_circular& operator=(const buffer_circular&) = delete;

		buffer_circular(buffer_circular&& otro) noexcept
			: m_buffer(otro.m_buffer), m_bufferEnd(otro.m_bufferEnd), m_capacity(otro.m_capacity),
			  m_size(otro.m_size), m_head(otro.m_head), m_tail(otro.m_tail)
		{
			otro.m_buffer = otro.m_bufferEnd = otro.m_head = otro.m_tail = nullptr;
			otro.m_capacity = otro.m_size = 0;
		}

		buffer_circular& operator=(buffer_circular&& otro) noexcept
		{
			if (this == &otro) return *this;
			std::free(m_buffer);
			m_buffer = otro.m_buffer;
			m_bufferEnd = otro.m_bufferEnd;
			m_capacity = otro.m_capacity;
			m_size = otro.m_size;
			m_head = otro.m_head;
			m_tail = otro.m_tail;
			otro.m_buffer = otro.m_bufferEnd = otro.m_head = otro.m_tail = nullptr;
			otro.m_capacity = otro.m_size = 0;
			return *this;
		}

		~buffer_circular() { std::free(m_buffer); }

		size_t capacity() const { return m_capacity; }
		size_t size() const { return m_size; }
		bool empty() const { return m_size == 0; }
		bool full() const { return m_capacity != 0 && m_size == m_capacity; }

		size_t tell_head() const { return m_buffer != nullptr ? static_cast<size_t>(m_head - m_buffer) : 0; }
		size_t tell_tail() const { return m_buffer != nullptr ? static_cast<size_t>(m_tail - m_buffer) : 0; }

		void set_capacity(size_t capacidad)
		{
			if (capacidad == 0) throw excepcion_buffer::capacidad_invalida;
			if (capacidad < m_size) throw excepcion_buffer::nueva_capacidad_insuficiente;
			if (capacidad == m_capacity) return;

			uint8_t* nuevo = static_cast<uint8_t*>(std::malloc(capacidad));
			if (nuevo == nullptr) throw std::bad_alloc();
			try { peek(nuevo, m_size); }
			catch (...) { std::free(nuevo); throw; }

			std::free(m_buffer);
			m_buffer = nuevo;
			m_bufferEnd = nuevo + capacidad;
			m_capacity = capacidad;
			m_tail = nuevo;
			m_head = nuevo + m_size;
			if (m_head == m_bufferEnd) m_head = m_buffer;
		}

		void ensure_capacity(size_t capacidad)
		{
			if (capacidad <= m_capacity) return;
			const size_t maximo = (std::numeric_limits<size_t>::max)();
			size_t nueva = m_capacity;
			if (nueva <= maximo - nueva / 2) nueva += nueva / 2;
			else nueva = capacidad;
			if (nueva < capacidad) nueva = capacidad;
			set_capacity(nueva);
		}

		void ensure_capacity_for_push(size_t cantidad)
		{
			if (cantidad > (std::numeric_limits<size_t>::max)() - m_size)
				throw excepcion_buffer::nueva_capacidad_insuficiente;
			ensure_capacity(m_size + cantidad);
		}

		mapeo_buffer push_map(size_t cantidad)
		{
			if (cantidad == 0) {
				mapeo_buffer vacio;
				vacio.first.buffer = m_head;
				return vacio;
			}
			if (cantidad > m_capacity - m_size) throw excepcion_buffer::capacidad_insuficiente;

			mapeo_buffer resultado;
			resultado.first.buffer = m_head;
			const size_t disponible = static_cast<size_t>(m_bufferEnd - m_head);
			if (cantidad > disponible) {
				resultado.first.size = disponible;
				resultado.rest.buffer = m_buffer;
				resultado.rest.size = cantidad - disponible;
				m_head = m_buffer + resultado.rest.size;
			}
			else {
				resultado.first.size = cantidad;
				resultado.rest.buffer = nullptr;
				resultado.rest.size = 0;
				m_head += cantidad;
			}

			if (m_head == m_bufferEnd) m_head = m_buffer;
			m_size += cantidad;
			return resultado;
		}

		mapeo_buffer peek_map(size_t cantidad) const
		{
			if (cantidad == 0) {
				mapeo_buffer vacio;
				vacio.first.buffer = m_tail;
				return vacio;
			}
			if (cantidad > m_size) throw excepcion_buffer::bytes_insuficientes;

			mapeo_buffer resultado;
			resultado.first.buffer = m_tail;
			const size_t disponible = static_cast<size_t>(m_bufferEnd - m_tail);
			if (cantidad > disponible) {
				resultado.first.size = disponible;
				resultado.rest.buffer = m_buffer;
				resultado.rest.size = cantidad - disponible;
			}
			else {
				resultado.first.size = cantidad;
				resultado.rest.buffer = nullptr;
				resultado.rest.size = 0;
			}
			return resultado;
		}

		mapeo_buffer take_map(size_t cantidad)
		{
			mapeo_buffer resultado = peek_map(cantidad);
			if (cantidad == 0) return resultado;
			if (resultado.rest.buffer != nullptr) m_tail = m_buffer + resultado.rest.size;
			else m_tail += resultado.first.size;
			if (m_tail == m_bufferEnd) m_tail = m_buffer;
			m_size -= cantidad;
			return resultado;
		}

		void push(const uint8_t* buffer, size_t cantidad)
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El origen del buffer no puede ser nulo");
			push_map(cantidad).write_from(buffer);
		}

		void push(uint8_t byte) { push(&byte, sizeof(byte)); }

		void take(uint8_t* buffer, size_t cantidad)
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El destino del buffer no puede ser nulo");
			take_map(cantidad).read_to(buffer);
		}

		uint8_t take()
		{
			uint8_t resultado = 0;
			take(&resultado, sizeof(resultado));
			return resultado;
		}

		void peek(uint8_t* buffer, size_t cantidad) const
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El destino del buffer no puede ser nulo");
			peek_map(cantidad).read_to(buffer);
		}

		uint8_t peek() const
		{
			uint8_t resultado = 0;
			peek(&resultado, sizeof(resultado));
			return resultado;
		}
	};

	/// Adaptador de buffer circular que opera con elementos de tipo T.
	template<typename T>
	class buffer_circular_tipado
	{
		static_assert(std::is_trivially_copyable_v<T>, "El buffer tipado requiere elementos trivialmente copiables");

	private:
		buffer_circular m_buffer;

		static size_t capacidad_bytes(size_t capacidad)
		{
			if (capacidad > (std::numeric_limits<size_t>::max)() / sizeof(T))
				throw excepcion_buffer::capacidad_invalida;
			return capacidad * sizeof(T);
		}

		static size_t cantidad_bytes(size_t cantidad)
		{
			if (cantidad > (std::numeric_limits<size_t>::max)() / sizeof(T))
				throw excepcion_buffer::nueva_capacidad_insuficiente;
			return cantidad * sizeof(T);
		}

	public:
		explicit buffer_circular_tipado(size_t capacidad) : m_buffer(capacidad_bytes(capacidad)) {}
		buffer_circular_tipado(const buffer_circular_tipado&) = delete;
		buffer_circular_tipado& operator=(const buffer_circular_tipado&) = delete;
		buffer_circular_tipado(buffer_circular_tipado&&) noexcept = default;
		buffer_circular_tipado& operator=(buffer_circular_tipado&&) noexcept = default;

		size_t size() const { return m_buffer.size() / sizeof(T); }
		size_t tell_head() const { return m_buffer.tell_head() / sizeof(T); }
		size_t tell_tail() const { return m_buffer.tell_tail() / sizeof(T); }

		void push(const T* buffer, size_t cantidad)
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El origen del buffer no puede ser nulo");
			m_buffer.push(reinterpret_cast<const uint8_t*>(buffer), cantidad_bytes(cantidad));
		}

		void push(const T& objeto) { m_buffer.push(reinterpret_cast<const uint8_t*>(&objeto), sizeof(T)); }

		void take(T* buffer, size_t cantidad)
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El destino del buffer no puede ser nulo");
			m_buffer.take(reinterpret_cast<uint8_t*>(buffer), cantidad_bytes(cantidad));
		}

		void take(T& objeto) { m_buffer.take(reinterpret_cast<uint8_t*>(&objeto), sizeof(T)); }

		T take()
		{
			T resultado{};
			take(resultado);
			return resultado;
		}

		void peek(T* buffer, size_t cantidad) const
		{
			if (cantidad == 0) return;
			if (buffer == nullptr) throw std::invalid_argument("El destino del buffer no puede ser nulo");
			m_buffer.peek(reinterpret_cast<uint8_t*>(buffer), cantidad_bytes(cantidad));
		}

		void peek(T& objeto) const { m_buffer.peek(reinterpret_cast<uint8_t*>(&objeto), sizeof(T)); }

		T peek() const
		{
			T resultado{};
			peek(resultado);
			return resultado;
		}
	};
}
