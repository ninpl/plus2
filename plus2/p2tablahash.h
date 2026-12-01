#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace p2
{
	enum class excepcion_tablahash
	{
		clave_inexistente,
		clave_duplicada,
		indice_fuera_de_rango,
		tabla_inestable
	};

	/// Funciones hash predeterminadas para tipos numéricos y cadenas C.
	class hashers_defecto_tablahash
	{
	public:
		static uint64_t hash(const char* clave);
		static uint64_t hash(bool clave);
		static uint64_t hash(int8_t clave);
		static uint64_t hash(int16_t clave);
		static uint64_t hash(int32_t clave);
		static uint64_t hash(int64_t clave);
		static uint64_t hash(uint8_t clave);
		static uint64_t hash(uint16_t clave);
		static uint64_t hash(uint32_t clave);
		static uint64_t hash(uint64_t clave);
		static uint64_t hash(float clave);
		static uint64_t hash(double clave);
	};

	template<typename TKey, typename TValue, typename THasher>
	class tabla_hash;

	template<typename TKey, typename TValue, typename THasher>
	class entrada_tablahash
	{
		friend class tabla_hash<TKey, TValue, THasher>;

	private:
		uint64_t m_hash;
		TKey m_key;
		TValue m_value;

		void move_assign_internal(entrada_tablahash& otra) noexcept(
			std::is_nothrow_move_assignable_v<TKey> &&
			std::is_nothrow_move_assignable_v<TValue>)
		{
			m_hash = otra.m_hash;
			m_key = std::move(otra.m_key);
			m_value = std::move(otra.m_value);
		}

	public:
		entrada_tablahash(uint64_t hash, const TKey& clave, const TValue& valor)
			: m_hash(hash), m_key(clave), m_value(valor) {}

		entrada_tablahash(uint64_t hash, const TKey& clave, TValue&& valor)
			: m_hash(hash), m_key(clave), m_value(std::move(valor)) {}

		entrada_tablahash(const entrada_tablahash&) = default;
		entrada_tablahash(entrada_tablahash&&) noexcept(
			std::is_nothrow_move_constructible_v<TKey> &&
			std::is_nothrow_move_constructible_v<TValue>) = default;
		entrada_tablahash& operator=(const entrada_tablahash&) = delete;
		entrada_tablahash& operator=(entrada_tablahash&&) = delete;

		const uint64_t& hash() const { return m_hash; }
		const TKey& key() const { return m_key; }
		TValue& value() { return m_value; }
		const TValue& value() const { return m_value; }
	};

	namespace detalle
	{
		template<typename TA, typename TB>
		bool claves_iguales(const TA& a, const TB& b)
		{
			if constexpr (std::is_pointer_v<std::decay_t<TA>> && std::is_pointer_v<std::decay_t<TB>> &&
				std::is_convertible_v<TA, const char*> && std::is_convertible_v<TB, const char*>) {
				const char* izquierda = a;
				const char* derecha = b;
				if (izquierda == nullptr || derecha == nullptr) return izquierda == derecha;
				return std::strcmp(izquierda, derecha) == 0;
			}
			else {
				return a == b;
			}
		}
	}

	/// Tabla hash que mantiene sus entradas ordenadas por hash para acelerar la búsqueda binaria.
	template<typename TKey, typename TValue, typename THasher = hashers_defecto_tablahash>
	class tabla_hash
	{
	public:
		using entry = entrada_tablahash<TKey, TValue, THasher>;
		using iterator = typename std::vector<entry>::iterator;
		using constiterator = typename std::vector<entry>::const_iterator;

	private:
		std::vector<entry> m_entries;
		bool m_ordenada = true;

		template<typename TComparable>
		int buscar_indice(const TComparable& clave, uint64_t hash) const
		{
			if (!m_ordenada) {
				for (size_t i = 0; i < m_entries.size(); ++i) {
					if (m_entries[i].hash() != hash || !detalle::claves_iguales(m_entries[i].key(), clave)) continue;
					if (i > static_cast<size_t>((std::numeric_limits<int>::max)()))
						throw std::overflow_error("p2::tabla_hash: índice fuera del rango int");
					return static_cast<int>(i);
				}
				return -1;
			}

			auto actual = std::lower_bound(m_entries.begin(), m_entries.end(), hash,
				[](const entry& elemento, uint64_t valor) { return elemento.hash() < valor; });

			for (; actual != m_entries.end() && actual->hash() == hash; ++actual) {
				if (!detalle::claves_iguales(actual->key(), clave)) continue;
				const size_t indice = static_cast<size_t>(actual - m_entries.begin());
				if (indice > static_cast<size_t>((std::numeric_limits<int>::max)()))
					throw std::overflow_error("p2::tabla_hash: índice fuera del rango int");
				return static_cast<int>(indice);
			}
			return -1;
		}

		template<typename TComparable>
		int buscar_indice(const TComparable& clave) const
		{
			return buscar_indice(clave, THasher::hash(clave));
		}

		void ordenar_si_necesario()
		{
			if (!m_ordenada) sort();
		}

		template<typename TValor>
		TValue& agregar_ordenado(const TKey& clave, TValor&& valor)
		{
			const uint64_t hash = THasher::hash(clave);
			entry nuevaEntrada(hash, clave, std::forward<TValor>(valor));
			ordenar_si_necesario();
			if (buscar_indice(nuevaEntrada.key(), hash) != -1) throw excepcion_tablahash::clave_duplicada;

			auto posicion = std::upper_bound(m_entries.begin(), m_entries.end(), hash,
				[](uint64_t valorHash, const entry& elemento) { return valorHash < elemento.hash(); });
			const size_t indice = static_cast<size_t>(posicion - m_entries.begin());
			if (m_entries.size() == m_entries.max_size())
				throw std::length_error("p2::tabla_hash: tamaño máximo excedido");

			if (indice == m_entries.size()) {
				m_entries.emplace_back(std::move_if_noexcept(nuevaEntrada));
				return m_entries.back().value();
			}

			std::vector<entry> nuevas;
			nuevas.reserve(m_entries.capacity() > m_entries.size() ? m_entries.capacity() : m_entries.size() + 1);
			for (size_t i = 0; i < indice; ++i)
				nuevas.emplace_back(std::move_if_noexcept(m_entries[i]));
			nuevas.emplace_back(std::move_if_noexcept(nuevaEntrada));
			for (size_t i = indice; i < m_entries.size(); ++i)
				nuevas.emplace_back(std::move_if_noexcept(m_entries[i]));
			m_entries.swap(nuevas);
			return m_entries[indice].value();
		}

	public:
		tabla_hash() = default;
		tabla_hash(const tabla_hash&) = default;
		tabla_hash(tabla_hash&&) noexcept = default;

		tabla_hash& operator=(const tabla_hash& otra)
		{
			if (this == &otra) return *this;
			std::vector<entry> nuevas(otra.m_entries);
			m_entries.swap(nuevas);
			m_ordenada = otra.m_ordenada;
			return *this;
		}

		tabla_hash& operator=(tabla_hash&& otra) noexcept
		{
			if (this == &otra) return *this;
			std::vector<entry> nuevas(std::move(otra.m_entries));
			m_entries.swap(nuevas);
			m_ordenada = otra.m_ordenada;
			otra.m_ordenada = true;
			return *this;
		}

		~tabla_hash() = default;

		void clear()
		{
			m_entries.clear();
			m_ordenada = true;
		}

		size_t len() const { return m_entries.size(); }
		size_t capacity() const { return m_entries.capacity(); }
		bool empty() const { return m_entries.empty(); }

		void ensure_memory(size_t cantidad)
		{
			if (cantidad > m_entries.max_size()) throw std::length_error("Capacidad de p2::tabla_hash demasiado grande");
			if (cantidad > m_entries.capacity()) m_entries.reserve(cantidad);
		}

		TValue& add_unsorted(const TKey& clave)
		{
			const uint64_t hash = THasher::hash(clave);
			entry nuevaEntrada(hash, clave, TValue{});
			m_entries.emplace_back(std::move_if_noexcept(nuevaEntrada));
			m_ordenada = false;
			return m_entries.back().value();
		}

		void add_unsorted(const TKey& clave, const TValue& valor)
		{
			const uint64_t hash = THasher::hash(clave);
			entry nuevaEntrada(hash, clave, valor);
			m_entries.emplace_back(std::move_if_noexcept(nuevaEntrada));
			m_ordenada = false;
		}

		TValue& add(const TKey& clave) { return agregar_ordenado(clave, TValue{}); }

		void add(const TKey& clave, const TValue& valor, bool ordenar = true)
		{
			if (ordenar) agregar_ordenado(clave, valor);
			else add_unsorted(clave, valor);
		}

		void set(const TKey& clave, const TValue& valor)
		{
			const int indice = buscar_indice(clave);
			if (indice == -1) {
				agregar_ordenado(clave, valor);
				return;
			}
			m_entries[static_cast<size_t>(indice)].value() = valor;
		}

		template<typename TComparable = TKey>
		void remove(const TComparable& clave)
		{
			const int indice = buscar_indice(clave);
			if (indice == -1) throw excepcion_tablahash::clave_inexistente;
			remove_at(static_cast<size_t>(indice));
		}

		void remove_at(size_t indice)
		{
			if (indice >= m_entries.size()) throw excepcion_tablahash::indice_fuera_de_rango;
			if (indice == m_entries.size() - 1) {
				m_entries.pop_back();
				return;
			}

			if constexpr (std::is_nothrow_move_assignable_v<TKey> && std::is_nothrow_move_assignable_v<TValue>) {
				for (size_t i = indice; i + 1 < m_entries.size(); ++i)
					m_entries[i].move_assign_internal(m_entries[i + 1]);
				m_entries.pop_back();
				return;
			}

			std::vector<entry> nuevas;
			nuevas.reserve(m_entries.capacity());
			for (size_t i = 0; i < m_entries.size(); ++i)
				if (i != indice) nuevas.emplace_back(std::move_if_noexcept(m_entries[i]));
			m_entries.swap(nuevas);
		}

		template<typename TComparable = TKey>
		bool contains(const TComparable& clave) const { return buscar_indice(clave) != -1; }

		template<typename TComparable = TKey>
		bool get(const TComparable& clave, TValue& valor) const
		{
			const int indice = buscar_indice(clave);
			if (indice == -1) return false;
			valor = m_entries[static_cast<size_t>(indice)].value();
			return true;
		}

		entry& at(size_t indice)
		{
			if (indice >= m_entries.size()) throw excepcion_tablahash::indice_fuera_de_rango;
			return m_entries[indice];
		}

		const entry& at(size_t indice) const
		{
			if (indice >= m_entries.size()) throw excepcion_tablahash::indice_fuera_de_rango;
			return m_entries[indice];
		}

		template<typename TComparable = TKey>
		TValue& operator[](const TComparable& clave)
		{
			const int indice = buscar_indice(clave);
			if (indice == -1) return add(clave);
			return m_entries[static_cast<size_t>(indice)].value();
		}

		template<typename TComparable = TKey>
		const TValue& operator[](const TComparable& clave) const
		{
			const int indice = buscar_indice(clave);
			if (indice == -1) throw excepcion_tablahash::clave_inexistente;
			return m_entries[static_cast<size_t>(indice)].value();
		}

		iterator begin() { return m_entries.begin(); }
		constiterator begin() const { return m_entries.begin(); }
		iterator end() { return m_entries.end(); }
		constiterator end() const { return m_entries.end(); }

		template<typename TComparable = TKey>
		int index_of(const TComparable& clave) const { return buscar_indice(clave); }

		void sort()
		{
			if (m_entries.size() < 2) { m_ordenada = true; return; }

			std::vector<size_t> orden;
			orden.reserve(m_entries.size());
			for (size_t i = 0; i < m_entries.size(); ++i) orden.push_back(i);
			std::stable_sort(orden.begin(), orden.end(), [this](size_t a, size_t b) {
				return m_entries[a].hash() < m_entries[b].hash();
			});

			std::vector<entry> nuevas;
			nuevas.reserve(m_entries.capacity());
			for (size_t indice : orden)
				nuevas.emplace_back(std::move_if_noexcept(m_entries[indice]));
			m_entries.swap(nuevas);
			m_ordenada = true;
		}
	};
}

#ifdef P2_IMPL

#include <cstdlib>

namespace p2
{
	uint64_t hashers_defecto_tablahash::hash(const char* clave)
	{
		if (clave == nullptr) return 0;

		constexpr uint64_t semilla = 0x2f97bc371e161991ull;
		constexpr uint64_t multiplicador = 0xc6a4a7935bd1e995ull;
		constexpr int desplazamiento = 47;

		const auto* datos = reinterpret_cast<const unsigned char*>(clave);
		size_t restante = std::strlen(clave);
		uint64_t resultado = semilla ^ (static_cast<uint64_t>(restante) * multiplicador);

		while (restante >= 8) {
			uint64_t bloque;
			std::memcpy(&bloque, datos, sizeof(bloque));
			bloque *= multiplicador;
			bloque ^= bloque >> desplazamiento;
			bloque *= multiplicador;
			resultado ^= bloque;
			resultado *= multiplicador;
			datos += 8;
			restante -= 8;
		}

		if (restante >= 7) resultado ^= static_cast<uint64_t>(datos[6]) << 48;
		if (restante >= 6) resultado ^= static_cast<uint64_t>(datos[5]) << 40;
		if (restante >= 5) resultado ^= static_cast<uint64_t>(datos[4]) << 32;
		if (restante >= 4) resultado ^= static_cast<uint64_t>(datos[3]) << 24;
		if (restante >= 3) resultado ^= static_cast<uint64_t>(datos[2]) << 16;
		if (restante >= 2) resultado ^= static_cast<uint64_t>(datos[1]) << 8;
		if (restante >= 1) {
			resultado ^= static_cast<uint64_t>(datos[0]);
			resultado *= multiplicador;
		}

		resultado ^= resultado >> desplazamiento;
		resultado *= multiplicador;
		resultado ^= resultado >> desplazamiento;
		return resultado;
	}

	uint64_t hashers_defecto_tablahash::hash(bool clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(int8_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(int16_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(int32_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(int64_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(uint8_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(uint16_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(uint32_t clave) { return static_cast<uint64_t>(clave); }
	uint64_t hashers_defecto_tablahash::hash(uint64_t clave) { return clave; }

	uint64_t hashers_defecto_tablahash::hash(float clave)
	{
		if (clave == 0.0f) return 0;
		uint32_t bits = 0;
		std::memcpy(&bits, &clave, sizeof(bits));
		return bits;
	}

	uint64_t hashers_defecto_tablahash::hash(double clave)
	{
		if (clave == 0.0) return 0;
		uint64_t bits = 0;
		std::memcpy(&bits, &clave, sizeof(bits));
		return bits;
	}
}

#endif // P2_IMPL
