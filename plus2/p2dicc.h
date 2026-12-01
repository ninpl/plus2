#pragma once

#include <algorithm>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#ifndef P2_DICC_ALLOC_STEP
#define P2_DICC_ALLOC_STEP 16
#endif

#ifndef P2_DICC_CHECK_FOR_DUPLICATE_KEYS
#define P2_DICC_CHECK_FOR_DUPLICATE_KEYS 1
#endif

namespace p2
{
	enum class excepcion_dicc
	{
		clave_inexistente,
		clave_duplicada,
		indice_fuera_de_rango
	};

	template<typename TKey, typename TValue>
	class dicc;

	template<typename TKey, typename TValue>
	class par_dicc
	{
		friend class dicc<TKey, TValue>;

	private:
		TKey m_key;
		TValue m_value;

	public:
		explicit par_dicc(const TKey& clave) : m_key(clave), m_value() {}
		par_dicc(const TKey& clave, const TValue& valor) : m_key(clave), m_value(valor) {}
		par_dicc(const par_dicc&) = default;
		par_dicc(par_dicc&&) noexcept(std::is_nothrow_move_constructible<TKey>::value && std::is_nothrow_move_constructible<TValue>::value) = default;
		par_dicc& operator=(const par_dicc&) = delete;
		par_dicc& operator=(par_dicc&&) = delete;

		const TKey& key() const { return m_key; }
		TValue& value() { return m_value; }
		const TValue& value() const { return m_value; }

	private:
		void move_assign_internal(par_dicc& otro) noexcept(
			std::is_nothrow_move_assignable<TKey>::value &&
			std::is_nothrow_move_assignable<TValue>::value)
		{
			m_key = std::move(otro.m_key);
			m_value = std::move(otro.m_value);
		}
	};

	template<typename TD, typename TP>
	class iterador_dicc
	{
	private:
		TD* m_dicc;
		size_t m_indice;

	public:
		using iterator_category = std::forward_iterator_tag;
		using value_type = TP;
		using difference_type = std::ptrdiff_t;
		using pointer = TP*;
		using reference = TP&;

		iterador_dicc(TD* diccionario, size_t indice) : m_dicc(diccionario), m_indice(indice) {}

		bool operator==(const iterador_dicc& otro) const { return m_dicc == otro.m_dicc && m_indice == otro.m_indice; }
		bool operator!=(const iterador_dicc& otro) const { return !(*this == otro); }

		iterador_dicc& operator++() { ++m_indice; return *this; }
		iterador_dicc operator++(int) { iterador_dicc anterior(*this); ++m_indice; return anterior; }

		reference operator*() const { return m_dicc->get_pair_at(m_indice); }
		pointer operator->() const { return &m_dicc->get_pair_at(m_indice); }
	};

	/// Diccionario genérico de pares clave/valor con almacenamiento contiguo.
	template<typename TKey, typename TValue>
	class dicc
	{
	public:
		using pair = par_dicc<TKey, TValue>;
		using iterator = iterador_dicc<dicc<TKey, TValue>, pair>;
		using constiterator = iterador_dicc<const dicc<TKey, TValue>, const pair>;

	private:
		using allocator_type = std::allocator<pair>;
		using traits = std::allocator_traits<allocator_type>;

		pair* m_pairs;
		size_t m_length;
		size_t m_allocSize;
		allocator_type m_allocator;

		void liberar_memoria() noexcept
		{
			clear();
			if (m_pairs != nullptr) {
				traits::deallocate(m_allocator, m_pairs, m_allocSize);
				m_pairs = nullptr;
				m_allocSize = 0;
			}
		}

		size_t siguiente_longitud() const
		{
			if (m_length >= traits::max_size(m_allocator))
				throw std::length_error("p2::dicc: tamaño máximo excedido");
			return m_length + 1;
		}

		pair& add_pair(const TKey& clave)
		{
			pair nuevo(clave);
			ensure_memory(siguiente_longitud());
			traits::construct(m_allocator, m_pairs + m_length, std::move_if_noexcept(nuevo));
			return m_pairs[m_length++];
		}

		pair& add_pair(const TKey& clave, const TValue& valor)
		{
			pair nuevo(clave, valor);
			ensure_memory(siguiente_longitud());
			traits::construct(m_allocator, m_pairs + m_length, std::move_if_noexcept(nuevo));
			return m_pairs[m_length++];
		}

	public:
		dicc() : m_pairs(nullptr), m_length(0), m_allocSize(0), m_allocator() {}

		dicc(const dicc& otro) : dicc()
		{
			try {
				ensure_memory(otro.m_length);
				for (size_t i = 0; i < otro.m_length; ++i)
					add_pair(otro.m_pairs[i].m_key, otro.m_pairs[i].m_value);
			}
			catch (...) {
				liberar_memoria();
				throw;
			}
		}

		dicc(dicc&& otro) noexcept
			: m_pairs(otro.m_pairs), m_length(otro.m_length), m_allocSize(otro.m_allocSize), m_allocator(std::move(otro.m_allocator))
		{
			otro.m_pairs = nullptr;
			otro.m_length = 0;
			otro.m_allocSize = 0;
		}

		dicc(std::initializer_list<pair> pares) : dicc()
		{
			try {
				ensure_memory(pares.size());
				for (const pair& elemento : pares) add_pair(elemento.m_key, elemento.m_value);
			}
			catch (...) {
				liberar_memoria();
				throw;
			}
		}

		~dicc() { liberar_memoria(); }

		dicc& operator=(const dicc& otro)
		{
			if (this == &otro) return *this;
			dicc copia(otro);
			swap(copia);
			return *this;
		}

		dicc& operator=(dicc&& otro) noexcept
		{
			if (this == &otro) return *this;
			liberar_memoria();
			m_pairs = otro.m_pairs;
			m_length = otro.m_length;
			m_allocSize = otro.m_allocSize;
			otro.m_pairs = nullptr;
			otro.m_length = 0;
			otro.m_allocSize = 0;
			return *this;
		}

		dicc& operator=(std::initializer_list<pair> pares)
		{
			dicc copia(pares);
			swap(copia);
			return *this;
		}

		void swap(dicc& otro) noexcept
		{
			using std::swap;
			swap(m_pairs, otro.m_pairs);
			swap(m_length, otro.m_length);
			swap(m_allocSize, otro.m_allocSize);
		}

		void clear() noexcept
		{
			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_pairs + i);
			m_length = 0;
		}

		size_t len() const { return m_length; }
		size_t allocsize() const { return m_allocSize; }
		bool empty() const { return m_length == 0; }

		int index_of(const TKey& clave) const
		{
			for (size_t i = 0; i < m_length; ++i) {
				if (!(m_pairs[i].m_key == clave)) continue;
				if (i > static_cast<size_t>((std::numeric_limits<int>::max)()))
					throw std::overflow_error("p2::dicc: índice fuera del rango int");
				return static_cast<int>(i);
			}
			return -1;
		}

		bool contains_key(const TKey& clave) const { return find_key(clave) != nullptr; }
		bool contains_value(const TValue& valor) const { return find_value(valor) != nullptr; }

		pair& get_pair(const TKey& clave)
		{
			pair* encontrado = find_key(clave);
			if (encontrado == nullptr) throw excepcion_dicc::clave_inexistente;
			return *encontrado;
		}

		const pair& get_pair(const TKey& clave) const
		{
			const pair* encontrado = find_key(clave);
			if (encontrado == nullptr) throw excepcion_dicc::clave_inexistente;
			return *encontrado;
		}

		pair& get_pair_at(size_t indice)
		{
			if (indice >= m_length) throw excepcion_dicc::indice_fuera_de_rango;
			return m_pairs[indice];
		}

		const pair& get_pair_at(size_t indice) const
		{
			if (indice >= m_length) throw excepcion_dicc::indice_fuera_de_rango;
			return m_pairs[indice];
		}

		pair& add(const TKey& clave)
		{
#if P2_DICC_CHECK_FOR_DUPLICATE_KEYS
			if (contains_key(clave)) throw excepcion_dicc::clave_duplicada;
#endif
			return add_pair(clave);
		}

		pair& add(const TKey& clave, const TValue& valor)
		{
#if P2_DICC_CHECK_FOR_DUPLICATE_KEYS
			if (contains_key(clave)) throw excepcion_dicc::clave_duplicada;
#endif
			return add_pair(clave, valor);
		}

		void set(const TKey& clave, const TValue& valor)
		{
			pair* encontrado = find_key(clave);
			if (encontrado == nullptr) {
				add_pair(clave, valor);
				return;
			}
			encontrado->m_value = valor;
		}

		void remove(const TKey& clave)
		{
			pair* encontrado = find_key(clave);
			if (encontrado == nullptr) throw excepcion_dicc::clave_inexistente;
			remove_at(static_cast<size_t>(encontrado - m_pairs));
		}

		void remove_at(size_t indice)
		{
			if (indice >= m_length) throw excepcion_dicc::indice_fuera_de_rango;
			if (indice == m_length - 1) {
				traits::destroy(m_allocator, m_pairs + indice);
				--m_length;
				return;
			}

			if constexpr (std::is_nothrow_move_assignable_v<TKey> && std::is_nothrow_move_assignable_v<TValue>) {
				for (size_t i = indice; i + 1 < m_length; ++i)
					m_pairs[i].move_assign_internal(m_pairs[i + 1]);
				traits::destroy(m_allocator, m_pairs + m_length - 1);
				--m_length;
				return;
			}

			pair* nuevo = traits::allocate(m_allocator, m_allocSize);
			size_t construidos = 0;
			try {
				for (size_t i = 0; i < m_length; ++i) {
					if (i == indice) continue;
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_pairs[i]));
					++construidos;
				}
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, m_allocSize);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_pairs + i);
			traits::deallocate(m_allocator, m_pairs, m_allocSize);
			m_pairs = nuevo;
			--m_length;
		}

		TValue& operator[](const TKey& clave)
		{
			pair* encontrado = find_key(clave);
			return encontrado != nullptr ? encontrado->m_value : add_pair(clave).m_value;
		}

		const TValue& operator[](const TKey& clave) const
		{
			const pair* encontrado = find_key(clave);
			if (encontrado == nullptr) throw excepcion_dicc::clave_inexistente;
			return encontrado->m_value;
		}

		iterator begin() { return iterator(this, 0); }
		constiterator begin() const { return constiterator(this, 0); }
		iterator end() { return iterator(this, m_length); }
		constiterator end() const { return constiterator(this, m_length); }

		pair* find_key(const TKey& clave)
		{
			for (size_t i = 0; i < m_length; ++i) if (m_pairs[i].m_key == clave) return m_pairs + i;
			return nullptr;
		}

		const pair* find_key(const TKey& clave) const
		{
			for (size_t i = 0; i < m_length; ++i) if (m_pairs[i].m_key == clave) return m_pairs + i;
			return nullptr;
		}

		pair* find_value(const TValue& valor)
		{
			for (size_t i = 0; i < m_length; ++i) if (m_pairs[i].m_value == valor) return m_pairs + i;
			return nullptr;
		}

		const pair* find_value(const TValue& valor) const
		{
			for (size_t i = 0; i < m_length; ++i) if (m_pairs[i].m_value == valor) return m_pairs + i;
			return nullptr;
		}

		void ensure_memory(size_t cantidad)
		{
			if (m_allocSize >= cantidad) return;
			static_assert(P2_DICC_ALLOC_STEP > 0, "P2_DICC_ALLOC_STEP debe ser mayor que cero");

			const size_t maximo = traits::max_size(m_allocator);
			if (cantidad > maximo) throw std::length_error("Capacidad de p2::dicc demasiado grande");
			const size_t paso = static_cast<size_t>(P2_DICC_ALLOC_STEP);
			const size_t resto = cantidad % paso;
			size_t capacidad = cantidad;
			if (resto != 0) {
				const size_t aumento = paso - resto;
				capacidad = aumento <= maximo - cantidad ? cantidad + aumento : maximo;
			}

			pair* nuevo = traits::allocate(m_allocator, capacidad);
			size_t construidos = 0;
			try {
				for (; construidos < m_length; ++construidos)
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_pairs[construidos]));
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, capacidad);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_pairs + i);
			if (m_pairs != nullptr) traits::deallocate(m_allocator, m_pairs, m_allocSize);
			m_pairs = nuevo;
			m_allocSize = capacidad;
		}

		template<typename TFunc>
		void sort(TFunc comparar)
		{
			if (m_length < 2) return;

			std::vector<size_t> orden(m_length);
			for (size_t i = 0; i < m_length; ++i) orden[i] = i;
			std::sort(orden.begin(), orden.end(), [this, &comparar](size_t a, size_t b) {
				return comparar(static_cast<const pair&>(m_pairs[a]), static_cast<const pair&>(m_pairs[b])) < 0;
			});

			pair* nuevo = traits::allocate(m_allocator, m_allocSize);
			size_t construidos = 0;
			try {
				for (size_t indice : orden) {
					traits::construct(m_allocator, nuevo + construidos, std::move_if_noexcept(m_pairs[indice]));
					++construidos;
				}
			}
			catch (...) {
				for (size_t i = 0; i < construidos; ++i) traits::destroy(m_allocator, nuevo + i);
				traits::deallocate(m_allocator, nuevo, m_allocSize);
				throw;
			}

			for (size_t i = 0; i < m_length; ++i) traits::destroy(m_allocator, m_pairs + i);
			traits::deallocate(m_allocator, m_pairs, m_allocSize);
			m_pairs = nuevo;
		}
	};
}
