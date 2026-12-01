#pragma once

#include <cstddef>
#include <cstdint>

namespace p2
{
	class stringsplit;
	class stringview;

	/// Cadena dinámica basada en memoria contigua y terminada en nulo.
	class string
	{
		friend class stringsplit;

	private:
		char* m_buffer;
		size_t m_length;
		size_t m_allocSize;

	public:
		string();
		string(const char* texto);
		string(const char* texto, size_t longitud);
		string(const char* texto, size_t inicio, size_t longitud);
		string(const string& otra);
		string(string&& otra) noexcept;
		~string();

		string& operator=(const char* texto);
		string& operator=(const string& otra);
		string& operator=(string&& otra) noexcept;

		size_t len() const;
		size_t size() const;
		size_t allocsize() const;
		const char* c_str() const;
		bool is_null() const;

		/// `indexof` y `lastindexof` devuelven -1 si no encuentran el elemento y lanzan `std::overflow_error` si el índice no cabe en `int`.
		int indexof(char caracter) const;
		int indexof(const char* texto) const;
		int lastindexof(char caracter) const;
		int lastindexof(const char* texto) const;

		bool contains(const char* texto) const;
		bool contains_nocase(const char* texto) const;
		bool startswith(const char* texto) const;
		bool endswith(const char* texto) const;

		stringsplit split(const char* separador, int limite = 0) const;
		stringsplit commandlinesplit() const;
		string substr(intptr_t inicio) const;
		string substr(intptr_t inicio, intptr_t longitud) const;

		void append(char caracter);
		void append(const char* texto);
		void append(const char* texto, size_t longitud);
		void append(const char* texto, size_t inicio, size_t longitud);
		void append(const string& otra);
		void insert(const char* texto, size_t posicion);
		void insert(const char* texto, size_t posicion, size_t longitud);
		void remove(size_t posicion, size_t longitud);

		string replace(char buscar, char reemplazar) const;
		string replace(const char* buscar, const char* reemplazar) const;
		string replace(const char* caracteres, char reemplazar) const;

		void setf(const char* formato, ...);
		void appendf(const char* formato, ...);
		string& operator+=(const char* texto);
		string& operator+=(const string& otra);
		string operator+(const char* texto) const;
		string operator+(const string& otra) const;

		string trim() const;
		string trim(const char* caracteres) const;
		string tolower() const;
		string toupper() const;

		int as_int() const;
		int64_t as_large_int() const;
		uint32_t as_uint() const;
		uint64_t as_large_uint() const;
		float as_float() const;
		double as_double() const;
		bool as_bool() const;

		bool operator==(const char* texto) const;
		bool operator==(const string& otra) const;
		bool operator!=(const char* texto) const;
		bool operator!=(const string& otra) const;
		operator const char*() const;
		char& operator[](int indice);
		const char& operator[](int indice) const;

		void set_length_unsafe(size_t longitud);
		void ensure_memory(size_t tamano);
		void ensure_not_null();

	private:
		void resize_memory(size_t tamano);
	};

	bool operator==(const char* texto, const string& cadena);
	string operator+(const char* izquierda, const string& derecha);
	string strprintf(const char* formato, ...);

	/// Resultado propietario de una división de cadena o línea de comandos.
	class stringsplit
	{
	private:
		char** m_buffer;
		size_t m_length;

	public:
		stringsplit(const char* texto, const char* separador, int limite = 0);
		stringsplit(const char* texto, bool lineaComandos);
		stringsplit(const stringsplit& otra);
		stringsplit(stringsplit&& otra) noexcept;
		~stringsplit();

		stringsplit& operator=(const stringsplit& otra);
		stringsplit& operator=(stringsplit&& otra) noexcept;

		size_t len() const;
		string operator[](size_t indice) const;
		const char* c_str(size_t indice) const;

	private:
		void add(const char* texto, size_t longitud);
		void clear() noexcept;
	};

	/// Vista no propietaria sobre un tramo de texto; su límite no tiene por qué terminar en nulo.
	class stringview
	{
	private:
		const char* m_texto;
		size_t m_length;

	public:
		stringview();
		stringview(const char* texto);
		stringview(const char* texto, size_t longitud);
		stringview(const string& cadena);
		stringview(string&& cadena) = delete;
		stringview(const string&& cadena) = delete;
		stringview(const stringview& otra);

		stringview& operator=(const stringview& otra);
		operator string() const;
		operator const char*() const;
		/// Devuelve el inicio del tramo; no garantiza un terminador nulo en su límite.
		const char* c_str() const;
		const char* data() const;
		size_t len() const;
		bool operator==(const char* texto) const;
		bool operator!=(const char* texto) const;
	};

#if defined(_MSC_VER)
	class str_to_wide
	{
	private:
		wchar_t* m_buffer;
		int m_size;
	public:
		explicit str_to_wide(const char* texto);
		~str_to_wide();
		str_to_wide(const str_to_wide&) = delete;
		str_to_wide& operator=(const str_to_wide&) = delete;
		operator const wchar_t*() const;
		wchar_t* buffer();
		int size() const;
	};

	class str_to_utf8
	{
	private:
		char* m_buffer;
		int m_size;
	public:
		explicit str_to_utf8(const wchar_t* texto);
		~str_to_utf8();
		str_to_utf8(const str_to_utf8&) = delete;
		str_to_utf8& operator=(const str_to_utf8&) = delete;
		operator const char*() const;
		operator string() const;
		char* buffer();
		int size() const;
	};
#endif
}

#ifdef P2_IMPL

#include <cctype>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

#if defined(_MSC_VER)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#endif

namespace p2
{
	namespace detalle
	{
		static constexpr size_t tamano_inicial = 24;

		inline size_t sumar_tamano(size_t a, size_t b)
		{
			if (b > (std::numeric_limits<size_t>::max)() - a)
				throw std::length_error("p2::string: tamaño excede el máximo representable");
			return a + b;
		}

		inline size_t longitud_con_nulo(size_t longitud)
		{
			return sumar_tamano(longitud, 1);
		}

		inline int indice_entero(size_t indice)
		{
			if (indice > static_cast<size_t>((std::numeric_limits<int>::max)()))
				throw std::overflow_error("p2::string: índice fuera del rango int");
			return static_cast<int>(indice);
		}

		inline bool normalizar_inicio(intptr_t inicio, size_t longitud, size_t& resultado) noexcept
		{
			if (inicio < 0) {
				const uintmax_t desplazamiento = static_cast<uintmax_t>(-(inicio + 1)) + 1;
				if (desplazamiento > static_cast<uintmax_t>(longitud)) return false;
				resultado = longitud - static_cast<size_t>(desplazamiento);
			}
			else {
				const uintmax_t indice = static_cast<uintmax_t>(inicio);
				if (indice >= static_cast<uintmax_t>(longitud)) return false;
				resultado = static_cast<size_t>(indice);
			}
			return resultado < longitud;
		}

		inline bool apunta_a_buffer(const char* texto, const char* buffer, size_t capacidad)
		{
			if (texto == nullptr || buffer == nullptr) return false;
			const uintptr_t origen = reinterpret_cast<uintptr_t>(texto);
			const uintptr_t inicio = reinterpret_cast<uintptr_t>(buffer);
			return origen >= inicio && origen - inicio < capacidad;
		}
	}

	string::string() : m_buffer(nullptr), m_length(0), m_allocSize(0) {}
	string::string(const char* texto) : string(texto, texto != nullptr ? std::strlen(texto) : 0) {}

	string::string(const char* texto, size_t longitud) : string()
	{
		if (texto == nullptr) return;
		ensure_memory(detalle::longitud_con_nulo(longitud));
		if (longitud != 0) std::memcpy(m_buffer, texto, longitud);
		m_length = longitud;
		m_buffer[m_length] = '\0';
	}

	string::string(const char* texto, size_t inicio, size_t longitud) : string()
	{
		if (texto == nullptr) return;
		const size_t total = std::strlen(texto);
		if (inicio >= total || longitud == 0) { ensure_memory(1); m_buffer[0] = '\0'; return; }
		if (longitud > total - inicio) longitud = total - inicio;
		ensure_memory(detalle::longitud_con_nulo(longitud));
		std::memcpy(m_buffer, texto + inicio, longitud);
		m_length = longitud;
		m_buffer[m_length] = '\0';
	}

	string::string(const string& otra) : string(otra.m_buffer, otra.m_length) {}
	string::string(string&& otra) noexcept : m_buffer(otra.m_buffer), m_length(otra.m_length), m_allocSize(otra.m_allocSize)
	{
		otra.m_buffer = nullptr; otra.m_length = 0; otra.m_allocSize = 0;
	}
	string::~string() { std::free(m_buffer); }

	string& string::operator=(const char* texto)
	{
		if (texto == m_buffer) return *this;
		if (texto == nullptr) { m_length = 0; if (m_buffer != nullptr) m_buffer[0] = '\0'; return *this; }
		if (detalle::apunta_a_buffer(texto, m_buffer, m_allocSize)) { string copia(texto); return *this = copia; }
		const size_t longitud = std::strlen(texto);
		ensure_memory(detalle::longitud_con_nulo(longitud));
		std::memmove(m_buffer, texto, longitud + 1);
		m_length = longitud;
		return *this;
	}

	string& string::operator=(const string& otra) { if (this != &otra) *this = otra.m_buffer; return *this; }
	string& string::operator=(string&& otra) noexcept
	{
		if (this == &otra) return *this;
		std::free(m_buffer);
		m_buffer = otra.m_buffer; m_length = otra.m_length; m_allocSize = otra.m_allocSize;
		otra.m_buffer = nullptr; otra.m_length = 0; otra.m_allocSize = 0;
		return *this;
	}

	size_t string::len() const { return m_length; }
	size_t string::size() const { return m_length; }
	size_t string::allocsize() const { return m_allocSize; }
	const char* string::c_str() const { return m_buffer != nullptr ? m_buffer : ""; }
	bool string::is_null() const { return m_buffer == nullptr; }

	int string::indexof(char caracter) const
	{
		if (m_buffer == nullptr || caracter == '\0') return -1;
		const char* p = std::strchr(m_buffer, caracter);
		return p != nullptr ? detalle::indice_entero(static_cast<size_t>(p - m_buffer)) : -1;
	}

	int string::indexof(const char* texto) const
	{
		if (m_buffer == nullptr || texto == nullptr) return -1;
		const char* p = std::strstr(m_buffer, texto);
		return p != nullptr ? detalle::indice_entero(static_cast<size_t>(p - m_buffer)) : -1;
	}

	int string::lastindexof(char caracter) const
	{
		if (m_buffer == nullptr) return -1;
		for (size_t i = m_length; i > 0; --i) if (m_buffer[i - 1] == caracter) return detalle::indice_entero(i - 1);
		return -1;
	}

	int string::lastindexof(const char* texto) const
	{
		if (m_buffer == nullptr || texto == nullptr) return -1;
		if (*texto == '\0') return detalle::indice_entero(m_length);
		const char* p = m_buffer;
		const char* ultima = nullptr;
		while ((p = std::strstr(p, texto)) != nullptr) { ultima = p; ++p; }
		return ultima != nullptr ? detalle::indice_entero(static_cast<size_t>(ultima - m_buffer)) : -1;
	}

	bool string::contains(const char* texto) const { return m_buffer != nullptr && texto != nullptr && std::strstr(m_buffer, texto) != nullptr; }

	bool string::contains_nocase(const char* texto) const
	{
		if (m_buffer == nullptr || texto == nullptr) return false;
		const size_t n = std::strlen(texto);
		if (n == 0) return true;
		if (n > m_length) return false;
		for (size_t i = 0; i <= m_length - n; ++i) {
			size_t j = 0;
			while (j < n && std::tolower(static_cast<unsigned char>(m_buffer[i + j])) == std::tolower(static_cast<unsigned char>(texto[j]))) ++j;
			if (j == n) return true;
		}
		return false;
	}

	bool string::startswith(const char* texto) const
	{
		if (m_buffer == nullptr || texto == nullptr) return false;
		const size_t n = std::strlen(texto);
		return n <= m_length && std::memcmp(m_buffer, texto, n) == 0;
	}

	bool string::endswith(const char* texto) const
	{
		if (m_buffer == nullptr || texto == nullptr) return false;
		const size_t n = std::strlen(texto);
		return n <= m_length && std::memcmp(m_buffer + m_length - n, texto, n) == 0;
	}

	stringsplit string::split(const char* separador, int limite) const { return stringsplit(m_buffer, separador, limite); }
	stringsplit string::commandlinesplit() const { return stringsplit(m_buffer, true); }

	string string::substr(intptr_t inicio) const
	{
		if (m_buffer == nullptr) return string("");
		size_t posicion = 0;
		if (!detalle::normalizar_inicio(inicio, m_length, posicion)) return string("");
		return string(m_buffer + posicion);
	}

	string string::substr(intptr_t inicio, intptr_t longitud) const
	{
		if (m_buffer == nullptr || longitud <= 0) return string("");
		size_t posicion = 0;
		if (!detalle::normalizar_inicio(inicio, m_length, posicion)) return string("");
		const size_t disponible = m_length - posicion;
		const size_t n = static_cast<uintmax_t>(longitud) > static_cast<uintmax_t>(disponible) ? disponible : static_cast<size_t>(longitud);
		return string(m_buffer + posicion, n);
	}

	void string::append(char caracter) { append(&caracter, 1); }
	void string::append(const char* texto) { if (texto != nullptr) append(texto, std::strlen(texto)); }

	void string::append(const char* texto, size_t longitud)
	{
		if (texto == nullptr || longitud == 0) return;
		const bool interno = detalle::apunta_a_buffer(texto, m_buffer, m_allocSize);
		const size_t desplazamiento = interno ? static_cast<size_t>(texto - m_buffer) : 0;
		const size_t nuevaLongitud = detalle::sumar_tamano(m_length, longitud);
		ensure_memory(detalle::longitud_con_nulo(nuevaLongitud));
		if (interno) texto = m_buffer + desplazamiento;
		std::memmove(m_buffer + m_length, texto, longitud);
		m_length = nuevaLongitud;
		m_buffer[m_length] = '\0';
	}

	void string::append(const char* texto, size_t inicio, size_t longitud)
	{
		if (texto == nullptr || longitud == 0) return;
		const size_t total = std::strlen(texto);
		if (inicio >= total) return;
		if (longitud > total - inicio) longitud = total - inicio;
		append(texto + inicio, longitud);
	}
	void string::append(const string& otra) { append(otra.m_buffer, otra.m_length); }

	void string::insert(const char* texto, size_t posicion) { if (texto != nullptr) insert(texto, posicion, std::strlen(texto)); }

	void string::insert(const char* texto, size_t posicion, size_t longitud)
	{
		if (texto == nullptr || longitud == 0 || posicion > m_length) return;
		string copia;
		if (detalle::apunta_a_buffer(texto, m_buffer, m_allocSize)) { copia = string(texto, longitud); texto = copia.c_str(); }
		const size_t nuevaLongitud = detalle::sumar_tamano(m_length, longitud);
		ensure_memory(detalle::longitud_con_nulo(nuevaLongitud));
		std::memmove(m_buffer + posicion + longitud, m_buffer + posicion, m_length - posicion + 1);
		std::memcpy(m_buffer + posicion, texto, longitud);
		m_length = nuevaLongitud;
	}

	void string::remove(size_t posicion, size_t longitud)
	{
		if (m_buffer == nullptr || posicion >= m_length || longitud == 0) return;
		if (longitud > m_length - posicion) longitud = m_length - posicion;
		std::memmove(m_buffer + posicion, m_buffer + posicion + longitud, m_length - posicion - longitud + 1);
		m_length -= longitud;
	}

	string string::replace(char buscar, char reemplazar) const
	{
		string resultado(*this);
		for (size_t i = 0; i < resultado.m_length; ++i) if (resultado.m_buffer[i] == buscar) resultado.m_buffer[i] = reemplazar;
		return resultado;
	}

	string string::replace(const char* buscar, const char* reemplazar) const
	{
		if (m_buffer == nullptr || buscar == nullptr || reemplazar == nullptr || *buscar == '\0') return *this;
		string resultado(*this);
		const size_t nBuscar = std::strlen(buscar);
		const size_t nReemplazo = std::strlen(reemplazar);
		size_t desde = 0;
		while (desde <= resultado.m_length) {
			const char* p = std::strstr(resultado.m_buffer + desde, buscar);
			if (p == nullptr) break;
			const size_t indice = static_cast<size_t>(p - resultado.m_buffer);
			resultado.remove(indice, nBuscar);
			resultado.insert(reemplazar, indice, nReemplazo);
			desde = indice + nReemplazo;
		}
		return resultado;
	}

	string string::replace(const char* caracteres, char reemplazar) const
	{
		if (m_buffer == nullptr || caracteres == nullptr || *caracteres == '\0') return *this;
		string resultado(*this);
		for (size_t i = 0; i < resultado.m_length; ++i) if (std::strchr(caracteres, resultado.m_buffer[i]) != nullptr) resultado.m_buffer[i] = reemplazar;
		return resultado;
	}

	void string::setf(const char* formato, ...)
	{
		if (formato == nullptr) return;
		va_list args; va_start(args, formato);
		va_list copia; va_copy(copia, args);
		const int n = std::vsnprintf(nullptr, 0, formato, copia);
		va_end(copia);
		if (n < 0) { va_end(args); return; }

		const size_t tamano = static_cast<size_t>(n) + 1;
		std::unique_ptr<char, decltype(&std::free)> temporal(
			static_cast<char*>(std::malloc(tamano)), &std::free);
		if (!temporal) { va_end(args); throw std::bad_alloc(); }

		const int escritos = std::vsnprintf(temporal.get(), tamano, formato, args);
		va_end(args);
		if (escritos < 0 || escritos > n) return;

		const size_t longitud = static_cast<size_t>(escritos);
		ensure_memory(detalle::longitud_con_nulo(longitud));
		std::memmove(m_buffer, temporal.get(), longitud + 1);
		m_length = longitud;
	}

	void string::appendf(const char* formato, ...)
	{
		if (formato == nullptr) return;
		va_list args; va_start(args, formato);
		va_list copia; va_copy(copia, args);
		const int n = std::vsnprintf(nullptr, 0, formato, copia); va_end(copia);
		if (n < 0) { va_end(args); return; }
		std::unique_ptr<char, decltype(&std::free)> temporal(
			static_cast<char*>(std::malloc(static_cast<size_t>(n) + 1)), &std::free);
		if (!temporal) { va_end(args); throw std::bad_alloc(); }
		const int escritos = std::vsnprintf(temporal.get(), static_cast<size_t>(n) + 1, formato, args);
		va_end(args);
		if (escritos < 0 || escritos > n) return;
		append(temporal.get(), static_cast<size_t>(escritos));
	}

	string& string::operator+=(const char* texto) { append(texto); return *this; }
	string& string::operator+=(const string& otra) { append(otra); return *this; }
	string string::operator+(const char* texto) const { string r(*this); r += texto; return r; }
	string string::operator+(const string& otra) const { string r(*this); r += otra; return r; }

	string string::trim() const { return trim("\n\r\t "); }

	string string::trim(const char* caracteres) const
	{
		if (m_buffer == nullptr || caracteres == nullptr || *caracteres == '\0') return *this;
		size_t inicio = 0;
		while (inicio < m_length && std::strchr(caracteres, m_buffer[inicio]) != nullptr) ++inicio;
		size_t fin = m_length;
		while (fin > inicio && std::strchr(caracteres, m_buffer[fin - 1]) != nullptr) --fin;
		return string(m_buffer + inicio, fin - inicio);
	}

	string string::tolower() const
	{
		string r(*this);
		for (size_t i = 0; i < r.m_length; ++i) r.m_buffer[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(r.m_buffer[i])));
		return r;
	}

	string string::toupper() const
	{
		string r(*this);
		for (size_t i = 0; i < r.m_length; ++i) r.m_buffer[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(r.m_buffer[i])));
		return r;
	}

	int string::as_int() const
	{
		if (m_buffer == nullptr) return 0;
		char* fin = nullptr;
		const long valor = std::strtol(m_buffer, &fin, 10);
		if (fin == m_buffer) return 0;
		if (valor > (std::numeric_limits<int>::max)()) return (std::numeric_limits<int>::max)();
		if (valor < (std::numeric_limits<int>::min)()) return (std::numeric_limits<int>::min)();
		return static_cast<int>(valor);
	}
	int64_t string::as_large_int() const { return m_buffer != nullptr ? static_cast<int64_t>(std::strtoll(m_buffer, nullptr, 10)) : 0; }
	uint32_t string::as_uint() const { return m_buffer != nullptr ? static_cast<uint32_t>(std::strtoull(m_buffer, nullptr, 10)) : 0; }
	uint64_t string::as_large_uint() const { return m_buffer != nullptr ? static_cast<uint64_t>(std::strtoull(m_buffer, nullptr, 10)) : 0; }
	float string::as_float() const { return m_buffer != nullptr ? std::strtof(m_buffer, nullptr) : 0.0f; }
	double string::as_double() const { return m_buffer != nullptr ? std::strtod(m_buffer, nullptr) : 0.0; }

	bool string::as_bool() const
	{
		if (m_buffer == nullptr) return false;
		const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(m_buffer[0])));
		return c == 't' || c == 'y' || c == '1';
	}

	bool string::operator==(const char* texto) const
	{
		if (texto == nullptr) return m_buffer == nullptr;
		if (m_buffer == nullptr) return *texto == '\0';
		return std::strcmp(m_buffer, texto) == 0;
	}

	bool string::operator==(const string& otra) const { return *this == otra.m_buffer; }
	bool string::operator!=(const char* texto) const { return !(*this == texto); }
	bool string::operator!=(const string& otra) const { return !(*this == otra); }
	string::operator const char*() const { return c_str(); }

	char& string::operator[](int indice)
	{
		static thread_local char nulo = '\0';
		if (m_buffer != nullptr && indice >= 0 && static_cast<size_t>(indice) < m_length) return m_buffer[indice];
		nulo = '\0';
		return nulo;
	}

	const char& string::operator[](int indice) const
	{
		static const char nulo = '\0';
		return m_buffer != nullptr && indice >= 0 && static_cast<size_t>(indice) < m_length ? m_buffer[indice] : nulo;
	}

	void string::set_length_unsafe(size_t longitud) { ensure_memory(detalle::longitud_con_nulo(longitud)); m_length = longitud; m_buffer[m_length] = '\0'; }

	void string::ensure_memory(size_t tamano)
	{
		if (tamano <= m_allocSize) return;
		size_t nuevo = m_allocSize != 0 ? m_allocSize : detalle::tamano_inicial;
		while (nuevo < tamano) {
			if (nuevo > (std::numeric_limits<size_t>::max)() / 2) { nuevo = tamano; break; }
			nuevo *= 2;
		}
		resize_memory(nuevo);
	}

	void string::ensure_not_null() { if (m_buffer == nullptr) { ensure_memory(1); m_buffer[0] = '\0'; } }

	void string::resize_memory(size_t tamano)
	{
		char* nuevo = static_cast<char*>(std::realloc(m_buffer, tamano));
		if (nuevo == nullptr) throw std::bad_alloc();
		m_buffer = nuevo;
		m_allocSize = tamano;
	}

	bool operator==(const char* texto, const string& cadena) { return cadena == texto; }
	string operator+(const char* izquierda, const string& derecha) { string r(izquierda); r += derecha; return r; }

	string strprintf(const char* formato, ...)
	{
		string r;
		if (formato == nullptr) return r;
		va_list args; va_start(args, formato);
		va_list copia; va_copy(copia, args);
		const int n = std::vsnprintf(nullptr, 0, formato, copia); va_end(copia);
		if (n >= 0) {
			try {
				r.ensure_memory(static_cast<size_t>(n) + 1);
				const int escritos = std::vsnprintf(const_cast<char*>(r.c_str()), r.allocsize(), formato, args);
				if (escritos >= 0 && escritos <= n) r.set_length_unsafe(static_cast<size_t>(escritos));
			}
			catch (...) { va_end(args); throw; }
		}
		va_end(args);
		return r;
	}

	stringsplit::stringsplit(const char* texto, const char* separador, int limite) : m_buffer(nullptr), m_length(0)
	{
		try {
			if (texto == nullptr) return;
			if (*texto == '\0') { add("", 0); return; }
			if (separador == nullptr || *separador == '\0') { add(texto, std::strlen(texto)); return; }
			const size_t n = std::strlen(separador);
			const char* actual = texto;
			while (true) {
				const char* p = std::strstr(actual, separador);
				if (p == nullptr || (limite > 0 && m_length >= static_cast<size_t>(limite - 1))) { add(actual, std::strlen(actual)); break; }
				add(actual, static_cast<size_t>(p - actual));
				actual = p + n;
				if (*actual == '\0') { add("", 0); break; }
			}
		}
		catch (...) { clear(); throw; }
	}

	stringsplit::stringsplit(const char* texto, bool lineaComandos) : m_buffer(nullptr), m_length(0)
	{
		(void)lineaComandos;
		try {
			if (texto == nullptr || *texto == '\0') return;
			string token;
			bool comillas = false, escape = false, activo = false;
			for (const char* p = texto; *p != '\0'; ++p) {
				const char c = *p;
				if (escape) { token.append(c); escape = false; activo = true; continue; }
				if (c == '\\') { escape = true; activo = true; continue; }
				if (c == '"') { comillas = !comillas; activo = true; continue; }
				if (!comillas && std::isspace(static_cast<unsigned char>(c))) {
					if (activo) { add(token.c_str(), token.len()); token = ""; activo = false; }
					continue;
				}
				token.append(c); activo = true;
			}
			if (escape) token.append('\\');
			if (activo) add(token.c_str(), token.len());
		}
		catch (...) { clear(); throw; }
	}

	stringsplit::stringsplit(const stringsplit& otra) : m_buffer(nullptr), m_length(0)
	{
		try {
			for (size_t i = 0; i < otra.m_length; ++i) add(otra.m_buffer[i], std::strlen(otra.m_buffer[i]));
		}
		catch (...) { clear(); throw; }
	}

	stringsplit::stringsplit(stringsplit&& otra) noexcept : m_buffer(otra.m_buffer), m_length(otra.m_length)
	{
		otra.m_buffer = nullptr; otra.m_length = 0;
	}

	stringsplit::~stringsplit() { clear(); }

	void stringsplit::clear() noexcept
	{
		for (size_t i = 0; i < m_length; ++i) std::free(m_buffer[i]);
		std::free(m_buffer);
		m_buffer = nullptr;
		m_length = 0;
	}

	stringsplit& stringsplit::operator=(const stringsplit& otra)
	{
		if (this == &otra) return *this;
		stringsplit copia(otra);
		return *this = std::move(copia);
	}

	stringsplit& stringsplit::operator=(stringsplit&& otra) noexcept
	{
		if (this == &otra) return *this;
		clear();
		m_buffer = otra.m_buffer; m_length = otra.m_length;
		otra.m_buffer = nullptr; otra.m_length = 0;
		return *this;
	}

	size_t stringsplit::len() const { return m_length; }
	string stringsplit::operator[](size_t indice) const { return indice < m_length ? string(m_buffer[indice]) : string(""); }
	const char* stringsplit::c_str(size_t indice) const { return indice < m_length ? m_buffer[indice] : ""; }

	void stringsplit::add(const char* texto, size_t longitud)
	{
		const size_t tamanoElemento = detalle::longitud_con_nulo(longitud);
		const size_t cantidad = detalle::sumar_tamano(m_length, 1);
		if (cantidad > (std::numeric_limits<size_t>::max)() / sizeof(char*))
			throw std::length_error("p2::stringsplit: demasiados elementos");
		char* elemento = static_cast<char*>(std::malloc(tamanoElemento));
		if (elemento == nullptr) throw std::bad_alloc();
		if (longitud != 0) std::memcpy(elemento, texto, longitud);
		elemento[longitud] = '\0';
		char** nuevo = static_cast<char**>(std::realloc(m_buffer, cantidad * sizeof(char*)));
		if (nuevo == nullptr) { std::free(elemento); throw std::bad_alloc(); }
		m_buffer = nuevo;
		m_buffer[m_length++] = elemento;
	}

	stringview::stringview() : m_texto(""), m_length(0) {}
	stringview::stringview(const char* texto) : m_texto(texto != nullptr ? texto : ""), m_length(texto != nullptr ? std::strlen(texto) : 0) {}
	stringview::stringview(const char* texto, size_t longitud) : m_texto(texto != nullptr ? texto : ""), m_length(texto != nullptr ? longitud : 0) {}
	stringview::stringview(const string& cadena) : m_texto(cadena.c_str()), m_length(cadena.len()) {}
	stringview::stringview(const stringview& otra) : m_texto(otra.m_texto), m_length(otra.m_length) {}
	stringview& stringview::operator=(const stringview& otra) { m_texto = otra.m_texto; m_length = otra.m_length; return *this; }
	stringview::operator string() const { return string(m_texto, m_length); }
	stringview::operator const char*() const { return m_texto; }
	const char* stringview::c_str() const { return m_texto; }
	size_t stringview::len() const { return m_length; }
	bool stringview::operator==(const char* texto) const { return texto == nullptr ? m_length == 0 : std::strlen(texto) == m_length && std::memcmp(m_texto, texto, m_length) == 0; }
	const char* stringview::data() const { return m_texto; }
	bool stringview::operator!=(const char* texto) const { return !(*this == texto); }

#if defined(_MSC_VER)
	str_to_wide::str_to_wide(const char* texto) : m_buffer(nullptr), m_size(0)
	{
		if (texto == nullptr) return;
		m_size = MultiByteToWideChar(CP_UTF8, 0, texto, -1, nullptr, 0);
		if (m_size <= 0) return;
		m_buffer = static_cast<wchar_t*>(std::malloc(static_cast<size_t>(m_size) * sizeof(wchar_t)));
		if (m_buffer == nullptr) throw std::bad_alloc();
		MultiByteToWideChar(CP_UTF8, 0, texto, -1, m_buffer, m_size);
	}
	str_to_wide::~str_to_wide() { std::free(m_buffer); }
	str_to_wide::operator const wchar_t*() const { return m_buffer != nullptr ? m_buffer : L""; }
	wchar_t* str_to_wide::buffer() { return m_buffer; }
	int str_to_wide::size() const { return m_size; }

	str_to_utf8::str_to_utf8(const wchar_t* texto) : m_buffer(nullptr), m_size(0)
	{
		if (texto == nullptr) return;
		m_size = WideCharToMultiByte(CP_UTF8, 0, texto, -1, nullptr, 0, nullptr, nullptr);
		if (m_size <= 0) return;
		m_buffer = static_cast<char*>(std::malloc(static_cast<size_t>(m_size)));
		if (m_buffer == nullptr) throw std::bad_alloc();
		WideCharToMultiByte(CP_UTF8, 0, texto, -1, m_buffer, m_size, nullptr, nullptr);
	}
	str_to_utf8::~str_to_utf8() { std::free(m_buffer); }
	str_to_utf8::operator const char*() const { return m_buffer != nullptr ? m_buffer : ""; }
	str_to_utf8::operator string() const { return string(m_buffer); }
	char* str_to_utf8::buffer() { return m_buffer; }
	int str_to_utf8::size() const { return m_size; }
#endif
}

#endif // P2_IMPL
