#pragma once

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace p2
{
	template<typename T>
	class lista;

	/// Iterador de avance para p2::lista.
	template<typename LT, typename T>
	class iterador_lista
	{
	private:
		LT* m_lista;
		size_t m_indice;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = T;
		using difference_type = std::ptrdiff_t;
		using pointer = T*;
		using reference = T&;

		iterador_lista(LT* lista, size_t indice) : m_lista(lista), m_indice(indice) {}

		bool operator==(const iterador_lista& otro) const { return m_lista == otro.m_lista && m_indice == otro.m_indice; }
		bool operator!=(const iterador_lista& otro) const { return !(*this == otro); }

		iterador_lista& operator++() { ++m_indice; return *this; }
		iterador_lista operator++(int) { iterador_lista anterior(*this); ++m_indice; return anterior; }

		reference operator*() const { return (*m_lista)[m_indice]; }
		pointer operator->() const { return &(*m_lista)[m_indice]; }
	};

	/// Contenedor dinámico de elementos con construcción y destrucción explícitas.
	template<typename T>
	class lista
	{
	public:
		using iterator = iterador_lista<lista<T>, T>;
		using constiterator = iterador_lista<const lista<T>, const T>;

	private:
		using allocator_type = std::allocator<T>;
		using traits = std::allocator_traits<allocator_type>;

		T* m_buffer;
		size_t m_length;
		size_t m_allocSize;
		allocator_type m_allocator;

		size_t siguiente_longitud() const
		{
			if (m_length == (std::numeric_limits<size_t>::max)())
				throw std::length_error("p2::lista: tamaño máximo excedido");
			return m_length + 1;
		}

		size_t capacidad_necesaria(size_t cantidad) const
		{
			const size_t maximo = traits::max_size(m_allocator);
			if (cantidad > maximo) throw std::length_error("p2::lista: capacidad máxima excedida");
			if (m_allocSize >= cantidad) return m_allocSize;
			size_t nueva = m_allocSize == 0 ? (maximo < 8 ? maximo : 8) : m_allocSize;
			while (nueva < cantidad) {
				const size_t incremento = nueva / 2;
				if (incremento == 0 || incremento > maximo - nueva) { nueva = cantidad; break; }
				nueva += incremento;
			}
			return nueva;
		}

		template<typename U>
		T& insertar_impl(size_t indice, U&& valor)
		{
			if constexpr (std::is_same_v<std::remove_cv_t<std::remove_reference_t<U>>, T>) {
				for (size_t i = 0; i < m_length; ++i) {
					if (std::addressof(valor) != m_buffer + i) continue;
					T temporal(std::forward<U>(valor));
					return insertar_impl(indice, std::move_if_noexcept(temporal));
				}
			}

			if (m_length < m_allocSize) {
				if constexpr (std::is_nothrow_move_assignable_v<T> && (std::is_nothrow_move_constructible_v<T> || std::is_copy_constructible_v<T>)) {
					traits::construct(m_allocator, m_buffer + m_length, std::move_if_noexcept(m_buffer[m_length - 1]));
					for (size_t i = m_length - 1; i > indice; --i)
						m_buffer[i] = std::move(m_buffer[i - 1]);
					m_buffer[indice] = std::move(static_cast<T&>(valor));
					++m_length;
					return m_buffer[indice];
				}
			}

			const size_t capacidad = capacidad_necesaria(siguiente_longitud());
			T* nuevo = traits::allocate(m_allocator, capacidad);
			size_t construidos = 0;

			try {
				for (size_t i = 0; i < indice; ++i, ++construidos)
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_buffer[i]));

				traits::construct(m_allocator, nuevo + construidos, std::forward<U>(valor));
				++construidos;

				for (size_t i = indice; i < m_length; ++i, ++construidos)
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_buffer[i]));
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, capacidad);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_buffer + i);
			if (m_buffer != nullptr) traits::deallocate(m_allocator, m_buffer, m_allocSize);

			m_buffer = nuevo;
			m_allocSize = capacidad;
			++m_length;
			return m_buffer[indice];
		}

		void liberar_memoria() noexcept
		{
			clear();
			if (m_buffer != nullptr) {
				traits::deallocate(m_allocator, m_buffer, m_allocSize);
				m_buffer = nullptr;
				m_allocSize = 0;
			}
		}

	public:
		lista() : m_buffer(nullptr), m_length(0), m_allocSize(0), m_allocator() {}

		lista(const lista& otra) : lista()
		{
			try {
				ensure_memory(otra.m_length);
				for (size_t i = 0; i < otra.m_length; ++i) add(otra.m_buffer[i]);
			}
			catch (...) {
				liberar_memoria();
				throw;
			}
		}

		lista(lista&& otra) noexcept
			: m_buffer(otra.m_buffer), m_length(otra.m_length), m_allocSize(otra.m_allocSize), m_allocator(std::move(otra.m_allocator))
		{
			otra.m_buffer = nullptr;
			otra.m_length = 0;
			otra.m_allocSize = 0;
		}

		lista(std::initializer_list<T> elementos) : lista()
		{
			try {
				ensure_memory(elementos.size());
				for (const T& elemento : elementos) add(elemento);
			}
			catch (...) {
				liberar_memoria();
				throw;
			}
		}

		~lista() { liberar_memoria(); }

		lista& operator=(const lista& otra)
		{
			if (this == &otra) return *this;
			lista copia(otra);
			swap(copia);
			return *this;
		}

		lista& operator=(lista&& otra) noexcept
		{
			if (this == &otra) return *this;
			liberar_memoria();
			m_buffer = otra.m_buffer;
			m_length = otra.m_length;
			m_allocSize = otra.m_allocSize;
			otra.m_buffer = nullptr;
			otra.m_length = 0;
			otra.m_allocSize = 0;
			return *this;
		}

		lista& operator=(std::initializer_list<T> elementos)
		{
			lista copia(elementos);
			swap(copia);
			return *this;
		}

		void swap(lista& otra) noexcept
		{
			using std::swap;
			swap(m_buffer, otra.m_buffer);
			swap(m_length, otra.m_length);
			swap(m_allocSize, otra.m_allocSize);
		}

		void clear() noexcept
		{
			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_buffer + i);
			m_length = 0;
		}

		size_t len() const { return m_length; }
		size_t allocsize() const { return m_allocSize; }
		bool empty() const { return m_length == 0; }

		void add(const T& elemento)
		{
			T copia(elemento);
			ensure_memory(siguiente_longitud());
			traits::construct(m_allocator, m_buffer + m_length, std::move_if_noexcept(copia));
			++m_length;
		}

		void add(T&& elemento)
		{
			T temporal(std::move(elemento));
			ensure_memory(siguiente_longitud());
			traits::construct(m_allocator, m_buffer + m_length, std::move(temporal));
			++m_length;
		}

		T& add()
		{
			ensure_memory(siguiente_longitud());
			traits::construct(m_allocator, m_buffer + m_length);
			return m_buffer[m_length++];
		}

		void insert(int indice, const T& elemento)
		{
			if (indice < 0 || static_cast<size_t>(indice) > m_length) return;
			if (static_cast<size_t>(indice) == m_length) { add(elemento); return; }
			T copia(elemento);
			insertar_impl(static_cast<size_t>(indice), std::move(copia));
		}

		void insert(int indice, T&& elemento)
		{
			if (indice < 0 || static_cast<size_t>(indice) > m_length) return;
			if (static_cast<size_t>(indice) == m_length) { add(std::move(elemento)); return; }
			T temporal(std::move(elemento));
			insertar_impl(static_cast<size_t>(indice), std::move(temporal));
		}

		T& insert(int indice)
		{
			if (indice < 0 || static_cast<size_t>(indice) > m_length)
				throw std::out_of_range("Indice fuera de rango en p2::lista::insert");
			if (static_cast<size_t>(indice) == m_length) return add();
			T temporal{};
			return insertar_impl(static_cast<size_t>(indice), std::move(temporal));
		}

		void remove(size_t indice)
		{
			if (indice >= m_length) return;
			if (indice == m_length - 1) {
				traits::destroy(m_allocator, m_buffer + indice);
				--m_length;
				return;
			}

			if constexpr (std::is_nothrow_move_assignable_v<T>) {
				for (size_t i = indice; i + 1 < m_length; ++i)
					m_buffer[i] = std::move(m_buffer[i + 1]);
				traits::destroy(m_allocator, m_buffer + m_length - 1);
				--m_length;
				return;
			}

			T* nuevo = traits::allocate(m_allocator, m_allocSize);
			size_t construidos = 0;
			try {
				for (size_t i = 0; i < m_length; ++i) {
					if (i == indice) continue;
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_buffer[i]));
					++construidos;
				}
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, m_allocSize);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_buffer + i);
			traits::deallocate(m_allocator, m_buffer, m_allocSize);
			m_buffer = nuevo;
			--m_length;
		}

		T& push() { return add(); }

		T pop()
		{
			assert(m_length > 0 && "No se puede extraer de una lista vacia");
			T resultado(std::move_if_noexcept(top()));
			remove(m_length - 1);
			return resultado;
		}

		T& top() { assert(m_length > 0); return m_buffer[m_length - 1]; }
		const T& top() const { assert(m_length > 0); return m_buffer[m_length - 1]; }

		int indexof(const T& elemento) const
		{
			for (size_t i = 0; i < m_length; ++i) if (m_buffer[i] == elemento) {
				if (i > static_cast<size_t>((std::numeric_limits<int>::max)()))
					throw std::overflow_error("p2::lista: índice fuera del rango int");
				return static_cast<int>(i);
			}
			return -1;
		}

		bool contains(const T& elemento) const { return indexof(elemento) != -1; }

		bool any(bool (*funcion)(T&))
		{
			if (funcion == nullptr) return false;
			for (size_t i = 0; i < m_length; ++i) if (funcion(m_buffer[i])) return true;
			return false;
		}

		bool any(bool (*funcion)(const T&)) const
		{
			if (funcion == nullptr) return false;
			for (size_t i = 0; i < m_length; ++i) if (funcion(m_buffer[i])) return true;
			return false;
		}

		void sort(int (*comparar)(const void*, const void*))
		{
			if (comparar == nullptr || m_length < 2) return;
			std::sort(m_buffer, m_buffer + m_length, [comparar](const T& a, const T& b) { return comparar(&a, &b) < 0; });
		}

		T* data() { return m_buffer; }
		const T* data() const { return m_buffer; }

		T& operator[](size_t indice) { return m_buffer[indice]; }
		const T& operator[](size_t indice) const { return m_buffer[indice]; }

		iterator begin() { return iterator(this, 0); }
		constiterator begin() const { return constiterator(this, 0); }
		iterator end() { return iterator(this, m_length); }
		constiterator end() const { return constiterator(this, m_length); }

		void ensure_memory(size_t cantidad)
		{
			if (m_allocSize >= cantidad) return;
			const size_t capacidad = capacidad_necesaria(cantidad);
			T* nuevo = traits::allocate(m_allocator, capacidad);
			size_t construidos = 0;
			try {
				for (; construidos < m_length; ++construidos)
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_buffer[construidos]));
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, capacidad);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_buffer + i);
			if (m_buffer != nullptr) traits::deallocate(m_allocator, m_buffer, m_allocSize);
			m_buffer = nuevo;
			m_allocSize = capacidad;
		}
	};
}
