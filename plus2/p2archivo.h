#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace p2
{
	namespace detalle
	{
		inline std::string mensaje_error(int codigo)
		{
#if defined(_MSC_VER)
			char mensaje[256] = {};
			if (strerror_s(mensaje, sizeof(mensaje), codigo) != 0) return "Error de archivo";
			return std::string(mensaje);
#else
			const char* mensaje = std::strerror(codigo);
			return mensaje != nullptr ? std::string(mensaje) : std::string("Error de archivo");
#endif
		}
	}

	enum class modo_archivo
	{
		ninguno,
		lectura,
		escritura,
		agregar
	};

	enum class modo_salto_linea
	{
		cr,
		lf,
		crlf
	};

	/// Excepción que conserva el código del error de archivo.
	class excepcion_archivo : public std::runtime_error
	{
	private:
		int m_codigo;

	public:
		explicit excepcion_archivo(int codigo)
			: std::runtime_error(codigo != 0 ? detalle::mensaje_error(codigo) : std::string("Error de archivo")), m_codigo(codigo) {}

		excepcion_archivo(int codigo, const char* mensaje)
			: std::runtime_error(mensaje != nullptr ? mensaje : "Error de archivo"), m_codigo(codigo) {}

		int posix_error() const noexcept { return m_codigo; }

		void posix_error_string(char* buffer, size_t maxlen) const
		{
			if (buffer == nullptr || maxlen == 0) return;
			std::snprintf(buffer, maxlen, "%s", what());
		}

		const char* posix_error_string() const noexcept { return what(); }
	};

	/// Acceso a archivos binarios y de texto mediante la biblioteca estándar de C.
	class archivo
	{
	private:
		std::string m_filename;
		modo_archivo m_mode;
		std::FILE* m_fh;
		size_t m_size;
		modo_salto_linea m_newlines;
		std::string m_readData;

		void cerrar_sin_excepcion() noexcept;

	public:
		archivo() noexcept;
		explicit archivo(const char* filename);
		archivo(const archivo&) = delete;
		archivo& operator=(const archivo&) = delete;
		archivo(archivo&& otro) noexcept;
		archivo& operator=(archivo&& otro) noexcept;
		~archivo();

		void open(const char* filename, modo_archivo mode);
		void open(modo_archivo mode);
		void close();

		size_t size();
		bool eof();
		void flush();

		modo_archivo get_mode() const noexcept;

		void set_pos(size_t posicion);
		size_t pos() const;

		size_t read(void* buffer, size_t tamano);
		size_t write(const void* buffer, size_t tamano);

		void set_newline(modo_salto_linea modo);

		const char* readline();
		const char* readtoend(size_t* out_size = nullptr);

		void writeline();
		void writeline(const char* texto);

		void writechar(char caracter);
		void writestring(const char* texto);
		void writestring(const char* texto, size_t longitud);
		void writeformat(const char* formato, ...);

		template<typename T>
		void read(T& valor)
		{
			static_assert(std::is_trivially_copyable_v<T>, "La lectura binaria requiere un tipo trivialmente copiable");
			unsigned char temporal[sizeof(T)];
			if (read(temporal, sizeof(T)) != sizeof(T))
				throw excepcion_archivo(0, "No se pudo leer el valor binario completo");
			std::memcpy(&valor, temporal, sizeof(T));
		}

		template<typename T>
		T read()
		{
			static_assert(std::is_trivially_copyable_v<T>, "La lectura binaria requiere un tipo trivialmente copiable");
			T resultado{};
			read(resultado);
			return resultado;
		}

		template<typename T>
		void write(const T& valor)
		{
			static_assert(std::is_trivially_copyable_v<T>, "La escritura binaria requiere un tipo trivialmente copiable");
			if (write(&valor, sizeof(T)) != sizeof(T))
				throw excepcion_archivo(0, "No se pudo escribir el valor binario completo");
		}
	};

	bool archivo_existe(const char* filename);
	size_t tamano_archivo(const char* filename);
}

#ifdef P2_IMPL

#include <cstdarg>
#include <cerrno>
#include <filesystem>
#include <limits>
#include <utility>
#if !defined(_WIN32)
#include <sys/types.h>
#endif

#if defined(_WIN32)
#include <cstdio>
#endif

namespace p2
{
	namespace detalle
	{
#if defined(_WIN32)
		using desplazamiento_archivo = __int64;
		inline desplazamiento_archivo obtener_posicion(std::FILE* archivo) { return ::_ftelli64(archivo); }
		inline int cambiar_posicion(std::FILE* archivo, desplazamiento_archivo posicion, int origen) { return ::_fseeki64(archivo, posicion, origen); }
#else
		using desplazamiento_archivo = off_t;
		inline desplazamiento_archivo obtener_posicion(std::FILE* archivo) { return ::ftello(archivo); }
		inline int cambiar_posicion(std::FILE* archivo, desplazamiento_archivo posicion, int origen) { return ::fseeko(archivo, posicion, origen); }
#endif
	}

	archivo::archivo() noexcept
		: m_mode(modo_archivo::ninguno), m_fh(nullptr), m_size(0), m_newlines(modo_salto_linea::lf) {}

	archivo::archivo(const char* filename) : archivo()
	{
		if (filename != nullptr) m_filename = filename;
	}

	archivo::archivo(archivo&& otro) noexcept
		: m_filename(std::move(otro.m_filename)), m_mode(otro.m_mode), m_fh(otro.m_fh),
		  m_size(otro.m_size), m_newlines(otro.m_newlines), m_readData(std::move(otro.m_readData))
	{
		otro.m_mode = modo_archivo::ninguno;
		otro.m_fh = nullptr;
		otro.m_size = 0;
	}

	archivo& archivo::operator=(archivo&& otro) noexcept
	{
		if (this == &otro) return *this;
		cerrar_sin_excepcion();
		m_filename = std::move(otro.m_filename);
		m_mode = otro.m_mode;
		m_fh = otro.m_fh;
		m_size = otro.m_size;
		m_newlines = otro.m_newlines;
		m_readData = std::move(otro.m_readData);
		otro.m_mode = modo_archivo::ninguno;
		otro.m_fh = nullptr;
		otro.m_size = 0;
		return *this;
	}

	archivo::~archivo() { cerrar_sin_excepcion(); }

	void archivo::cerrar_sin_excepcion() noexcept
	{
		if (m_fh != nullptr) std::fclose(m_fh);
		m_fh = nullptr;
		m_mode = modo_archivo::ninguno;
		m_size = 0;
	}

	void archivo::open(const char* filename, modo_archivo mode)
	{
		if (filename == nullptr || *filename == '\0')
			throw excepcion_archivo(EINVAL, "La ruta del archivo no puede estar vacia");
		if (mode != modo_archivo::lectura && mode != modo_archivo::escritura && mode != modo_archivo::agregar)
			throw excepcion_archivo(EINVAL, "El modo de apertura no es valido");

		cerrar_sin_excepcion();
		m_filename = filename;
		open(mode);
	}

	void archivo::open(modo_archivo mode)
	{
		if (m_filename.empty()) throw excepcion_archivo(EINVAL, "No se ha especificado una ruta de archivo");
		if (mode != modo_archivo::lectura && mode != modo_archivo::escritura && mode != modo_archivo::agregar)
			throw excepcion_archivo(EINVAL, "El modo de apertura no es valido");

		cerrar_sin_excepcion();

		const char* modo = nullptr;
		switch (mode) {
			case modo_archivo::lectura: modo = "rb"; break;
			case modo_archivo::escritura: modo = "wb"; break;
			case modo_archivo::agregar: modo = "ab"; break;
			default: throw excepcion_archivo(EINVAL, "El modo de apertura no es valido");
		}

		int error = 0;
#if defined(_WIN32)
		const std::filesystem::path ruta = std::filesystem::u8path(m_filename);
		error = _wfopen_s(&m_fh, ruta.c_str(), std::filesystem::path(modo).c_str());
#else
		m_fh = std::fopen(m_filename.c_str(), modo);
		if (m_fh == nullptr) error = errno;
#endif
		if (m_fh == nullptr) {
			m_mode = modo_archivo::ninguno;
			throw excepcion_archivo(error);
		}

		m_mode = mode;
		m_readData.clear();
		try { m_size = size(); }
		catch (...) { cerrar_sin_excepcion(); throw; }
	}

	void archivo::close()
	{
		if (m_fh == nullptr) return;
		std::FILE* archivoActual = m_fh;
		m_fh = nullptr;
		m_mode = modo_archivo::ninguno;
		m_size = 0;
		if (std::fclose(archivoActual) != 0) throw excepcion_archivo(errno);
	}

	size_t archivo::size()
	{
		if (m_fh == nullptr) return 0;
		const detalle::desplazamiento_archivo posicionActual = detalle::obtener_posicion(m_fh);
		if (posicionActual < 0) throw excepcion_archivo(errno);
		if (detalle::cambiar_posicion(m_fh, 0, SEEK_END) != 0) throw excepcion_archivo(errno);
		const detalle::desplazamiento_archivo final = detalle::obtener_posicion(m_fh);
		const int error = errno;
		if (detalle::cambiar_posicion(m_fh, posicionActual, SEEK_SET) != 0) throw excepcion_archivo(errno);
		if (final < 0) throw excepcion_archivo(error);
		if (static_cast<uint64_t>(final) > static_cast<uint64_t>((std::numeric_limits<size_t>::max)()))
			throw excepcion_archivo(EOVERFLOW, "El tamaño del archivo excede la capacidad de size_t");
		m_size = static_cast<size_t>(final);
		return m_size;
	}

	bool archivo::eof()
	{
		if (m_fh == nullptr) return true;
		return pos() >= size();
	}

	void archivo::flush()
	{
		if (m_fh != nullptr && std::fflush(m_fh) != 0) throw excepcion_archivo(errno);
	}

	modo_archivo archivo::get_mode() const noexcept { return m_mode; }

	void archivo::set_pos(size_t posicion)
	{
		if (m_fh == nullptr) return;
		if (static_cast<uint64_t>(posicion) > static_cast<uint64_t>((std::numeric_limits<detalle::desplazamiento_archivo>::max)()))
			throw excepcion_archivo(EINVAL, "La posicion solicitada excede el limite del archivo");
		if (detalle::cambiar_posicion(m_fh, static_cast<detalle::desplazamiento_archivo>(posicion), SEEK_SET) != 0)
			throw excepcion_archivo(errno);
	}

	size_t archivo::pos() const
	{
		if (m_fh == nullptr) return 0;
		const detalle::desplazamiento_archivo posicion = detalle::obtener_posicion(m_fh);
		if (posicion < 0) throw excepcion_archivo(errno);
		if (static_cast<uint64_t>(posicion) > static_cast<uint64_t>((std::numeric_limits<size_t>::max)()))
			throw excepcion_archivo(EOVERFLOW, "La posicion del archivo excede la capacidad de size_t");
		return static_cast<size_t>(posicion);
	}

	size_t archivo::read(void* buffer, size_t tamano)
	{
		if (m_fh == nullptr || buffer == nullptr || tamano == 0) return 0;
		const size_t leidos = std::fread(buffer, 1, tamano, m_fh);
		if (leidos < tamano && std::ferror(m_fh)) throw excepcion_archivo(errno);
		return leidos;
	}

	size_t archivo::write(const void* buffer, size_t tamano)
	{
		if (m_fh == nullptr || buffer == nullptr || tamano == 0) return 0;
		const size_t escritos = std::fwrite(buffer, 1, tamano, m_fh);
		if (escritos < tamano && std::ferror(m_fh)) throw excepcion_archivo(errno);
		const detalle::desplazamiento_archivo posicion = detalle::obtener_posicion(m_fh);
		if (posicion < 0) throw excepcion_archivo(errno);
		if (static_cast<uintmax_t>(posicion) > static_cast<uintmax_t>((std::numeric_limits<size_t>::max)()))
			throw excepcion_archivo(EOVERFLOW, "La posicion del archivo excede la capacidad de size_t");
		if (static_cast<size_t>(posicion) > m_size) m_size = static_cast<size_t>(posicion);
		return escritos;
	}

	void archivo::set_newline(modo_salto_linea modo) { m_newlines = modo; }

	const char* archivo::readline()
	{
		m_readData.clear();
		if (m_fh == nullptr) return "";

		while (true) {
			const int caracter = std::fgetc(m_fh);
			if (caracter == EOF) {
				if (std::ferror(m_fh)) throw excepcion_archivo(errno);
				break;
			}
			if (caracter == '\n') break;
			if (caracter == '\r') {
				const int siguiente = std::fgetc(m_fh);
				if (siguiente == EOF && std::ferror(m_fh)) throw excepcion_archivo(errno);
				if (siguiente != '\n' && siguiente != EOF && std::ungetc(siguiente, m_fh) == EOF)
					throw excepcion_archivo(errno);
				break;
			}
			m_readData.push_back(static_cast<char>(caracter));
		}

		return m_readData.c_str();
	}

	const char* archivo::readtoend(size_t* out_size)
	{
		if (out_size != nullptr) *out_size = 0;
		if (m_fh == nullptr) return nullptr;
		const size_t posicion = pos();
		const size_t tamanoActual = size();
		const size_t restante = posicion < tamanoActual ? tamanoActual - posicion : 0;
		m_readData.resize(restante);
		const size_t leidos = restante != 0 ? read(m_readData.data(), restante) : 0;
		m_readData.resize(leidos);
		if (out_size != nullptr) *out_size = leidos;
		return m_readData.c_str();
	}

	void archivo::writeline()
	{
		const char* salto = "\n";
		size_t longitud = 1;
		if (m_newlines == modo_salto_linea::cr) salto = "\r";
		else if (m_newlines == modo_salto_linea::crlf) { salto = "\r\n"; longitud = 2; }
		write(salto, longitud);
	}

	void archivo::writeline(const char* texto)
	{
		if (texto != nullptr) writestring(texto);
		writeline();
	}

	void archivo::writechar(char caracter) { write(&caracter, 1); }
	void archivo::writestring(const char* texto) { if (texto != nullptr) write(texto, std::strlen(texto)); }
	void archivo::writestring(const char* texto, size_t longitud) { if (texto != nullptr) write(texto, longitud); }

	void archivo::writeformat(const char* formato, ...)
	{
		if (m_fh == nullptr || formato == nullptr) return;
		va_list argumentos;
		va_start(argumentos, formato);
		const int resultado = std::vfprintf(m_fh, formato, argumentos);
		va_end(argumentos);
		if (resultado < 0) throw excepcion_archivo(errno);
		const detalle::desplazamiento_archivo posicion = detalle::obtener_posicion(m_fh);
		if (posicion < 0) throw excepcion_archivo(errno);
		if (static_cast<uintmax_t>(posicion) > static_cast<uintmax_t>((std::numeric_limits<size_t>::max)()))
			throw excepcion_archivo(EOVERFLOW, "La posicion del archivo excede la capacidad de size_t");
		if (static_cast<size_t>(posicion) > m_size) m_size = static_cast<size_t>(posicion);
	}

	bool archivo_existe(const char* filename)
	{
		if (filename == nullptr || *filename == '\0') return false;
		std::error_code error;
		return std::filesystem::exists(std::filesystem::u8path(filename), error) && !error;
	}

	size_t tamano_archivo(const char* filename)
	{
		if (filename == nullptr || *filename == '\0') return 0;
		std::error_code error;
		const auto tamano = std::filesystem::file_size(std::filesystem::u8path(filename), error);
		if (error) return 0;
		if (tamano > static_cast<uintmax_t>((std::numeric_limits<size_t>::max)()))
			throw excepcion_archivo(EOVERFLOW, "El tamaño del archivo excede la capacidad de size_t");
		return static_cast<size_t>(tamano);
	}
}

#endif // P2_IMPL
