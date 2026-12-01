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
	enum class excepcion_conj
	{
		valor_inexistente,
		valor_duplicado,
		indice_fuera_de_rango,
		conjunto_inestable
	};

	/// Funciones hash predeterminadas para tipos numéricos y cadenas C.
	class hashers_defecto_conj
	{
	public:
		static uint64_t hash(const char* valor);
		static uint64_t hash(bool valor);
		static uint64_t hash(int8_t valor);
		static uint64_t hash(int16_t valor);
		static uint64_t hash(int32_t valor);
		static uint64_t hash(int64_t valor);
		static uint64_t hash(uint8_t valor);
		static uint64_t hash(uint16_t valor);
		static uint64_t hash(uint32_t valor);
		static uint64_t hash(uint64_t valor);
		static uint64_t hash(float valor);
		static uint64_t hash(double valor);
	};

	template<typename T>
	class entrada_conj
	{
	private:
		uint64_t m_hash;
		T m_value;

	public:
		entrada_conj(uint64_t hash, const T& valor) : m_hash(hash), m_value(valor) {}
		entrada_conj(uint64_t hash, T&& valor) : m_hash(hash), m_value(std::move(valor)) {}

		uint64_t& hash() { return m_hash; }
		T& value() { return m_value; }
		const uint64_t& hash() const { return m_hash; }
		const T& value() const { return m_value; }
	};

	namespace detalle
	{
		template<typename TA, typename TB>
		bool valores_iguales(const TA& a, const TB& b)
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

	/// Conjunto de valores únicos mantenidos en orden de hash.
	template<typename T, typename THasher = hashers_defecto_conj>
	class conj
	{
	public:
		using entry = entrada_conj<T>;
		using iterator = typename std::vector<entry>::iterator;
		using constiterator = typename std::vector<entry>::const_iterator;

	private:
		std::vector<entry> m_entries;
		bool m_ordenado = true;

		template<typename TComparable>
		int buscar_indice(const TComparable& valor, uint64_t hash) const
		{
			if (!m_ordenado) {
				for (size_t i = 0; i < m_entries.size(); ++i)
					if (m_entries[i].hash() == hash && detalle::valores_iguales(m_entries[i].value(), valor))
						return static_cast<int>(i);
				return -1;
			}

			auto actual = std::lower_bound(m_entries.begin(), m_entries.end(), hash,
				[](const entry& elemento, uint64_t valorHash) { return elemento.hash() < valorHash; });

			for (; actual != m_entries.end() && actual->hash() == hash; ++actual) {
				if (detalle::valores_iguales(actual->value(), valor))
					return static_cast<int>(actual - m_entries.begin());
			}
			return -1;
		}

		template<typename TComparable>
		int buscar_indice(const TComparable& valor) const
		{
			return buscar_indice(valor, THasher::hash(valor));
		}

	public:
		conj() = default;
		conj(const conj&) = default;
		conj(conj&&) noexcept = default;
		conj& operator=(const conj&) = default;
		conj& operator=(conj&&) noexcept = default;
		~conj() = default;

		void clear()
		{
			m_entries.clear();
			m_ordenado = true;
		}

		size_t len() const { return m_entries.size(); }
		size_t capacity() const { return m_entries.capacity(); }
		bool empty() const { return m_entries.empty(); }

		void ensure_memory(size_t cantidad)
		{
			if (cantidad > m_entries.max_size()) throw std::length_error("Capacidad de p2::conj demasiado grande");
			if (cantidad > m_entries.capacity()) m_entries.reserve(cantidad);
		}

		void add_unsorted(const T& valor)
		{
			m_entries.emplace_back(THasher::hash(valor), valor);
			m_ordenado = false;
		}

		void add_unsorted(T&& valor)
		{
			const uint64_t hash = THasher::hash(valor);
			m_entries.emplace_back(hash, std::move(valor));
			m_ordenado = false;
		}

		void add(const T& valor)
		{
			if (!m_ordenado) sort();
			const uint64_t hash = THasher::hash(valor);
			if (buscar_indice(valor, hash) != -1) throw excepcion_conj::valor_duplicado;

			auto posicion = std::upper_bound(m_entries.begin(), m_entries.end(), hash,
				[](uint64_t valorHash, const entry& elemento) { return valorHash < elemento.hash(); });
			m_entries.emplace(posicion, hash, valor);
		}

		void add(T&& valor)
		{
			if (!m_ordenado) sort();
			const uint64_t hash = THasher::hash(valor);
			if (buscar_indice(valor, hash) != -1) throw excepcion_conj::valor_duplicado;

			auto posicion = std::upper_bound(m_entries.begin(), m_entries.end(), hash,
				[](uint64_t valorHash, const entry& elemento) { return valorHash < elemento.hash(); });
			m_entries.emplace(posicion, hash, std::move(valor));
		}

		template<typename TComparable = T>
		void remove(const TComparable& valor)
		{
			const int indice = buscar_indice(valor);
			if (indice == -1) throw excepcion_conj::valor_inexistente;
			remove_at(static_cast<size_t>(indice));
		}

		void remove_at(size_t indice)
		{
			if (indice >= m_entries.size()) throw excepcion_conj::indice_fuera_de_rango;
			m_entries.erase(m_entries.begin() + static_cast<std::ptrdiff_t>(indice));
		}

		template<typename TComparable = T>
		bool contains(const TComparable& valor) const { return buscar_indice(valor) != -1; }

		entry& at(size_t indice)
		{
			if (indice >= m_entries.size()) throw excepcion_conj::indice_fuera_de_rango;
			return m_entries[indice];
		}

		const entry& at(size_t indice) const
		{
			if (indice >= m_entries.size()) throw excepcion_conj::indice_fuera_de_rango;
			return m_entries[indice];
		}

		iterator begin() { return m_entries.begin(); }
		constiterator begin() const { return m_entries.begin(); }
		iterator end() { return m_entries.end(); }
		constiterator end() const { return m_entries.end(); }

		template<typename TComparable = T>
		int index_of(const TComparable& valor) const { return buscar_indice(valor); }

		void sort()
		{
			std::stable_sort(m_entries.begin(), m_entries.end(),
				[](const entry& a, const entry& b) { return a.hash() < b.hash(); });
			m_ordenado = true;
		}
	};

	template<typename T, typename THasher = hashers_defecto_conj>
	using conjunto = conj<T, THasher>;
}

#ifdef P2_IMPL

namespace p2
{
	uint64_t hashers_defecto_conj::hash(const char* valor)
	{
		if (valor == nullptr) return 0;

		constexpr uint64_t semilla = 0x2f97bc371e161991ull;
		constexpr uint64_t multiplicador = 0xc6a4a7935bd1e995ull;
		constexpr int desplazamiento = 47;

		const auto* datos = reinterpret_cast<const unsigned char*>(valor);
		size_t restante = std::strlen(valor);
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

	uint64_t hashers_defecto_conj::hash(bool valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(int8_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(int16_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(int32_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(int64_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(uint8_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(uint16_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(uint32_t valor) { return static_cast<uint64_t>(valor); }
	uint64_t hashers_defecto_conj::hash(uint64_t valor) { return valor; }

	uint64_t hashers_defecto_conj::hash(float valor)
	{
		if (valor == 0.0f) return 0;
		uint32_t bits = 0;
		std::memcpy(&bits, &valor, sizeof(bits));
		return bits;
	}

	uint64_t hashers_defecto_conj::hash(double valor)
	{
		if (valor == 0.0) return 0;
		uint64_t bits = 0;
		std::memcpy(&bits, &valor, sizeof(bits));
		return bits;
	}
}

#endif // P2_IMPL
