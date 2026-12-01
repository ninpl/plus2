#pragma once

#include <cstddef>
#include "p2string.h"

namespace p2
{
	namespace ruta
	{
		/// Obtiene la extensión del archivo, incluido el punto inicial.
		string obtener_extension(const stringview& ruta);

		/// Indica si la ruta contiene una extensión en su nombre de archivo.
		bool tiene_extension(const stringview& ruta);

		/// Sustituye la extensión de una ruta o añade una nueva si no existe.
		string cambiar_extension(const stringview& ruta, const stringview& extension);

		/// Elimina la extensión del nombre de archivo.
		string quitar_extension(const stringview& ruta);

		/// Combina dos rutas separándolas con una barra cuando sea necesario.
		string unir(const stringview& rutaA, const stringview& rutaB);

		/// Compara dos rutas; considera equivalentes las barras y contrabarras.
		bool iguales(const stringview& rutaA, const stringview& rutaB, bool sensibleMayusculas);

		/// Obtiene el directorio contenedor, conservando el separador final.
		string obtener_directorio(const stringview& ruta);

		/// Obtiene el nombre del archivo, incluida su extensión.
		string obtener_nombre_archivo(const stringview& ruta);

		/// Obtiene el nombre del archivo sin su extensión.
		string obtener_nombre_sin_extension(const stringview& ruta);
	}
}

#ifdef P2_IMPL

#include <cctype>

namespace p2
{
	namespace ruta
	{
		namespace detalle
		{
			static constexpr size_t no_encontrado = static_cast<size_t>(-1);

			inline bool es_separador(char caracter)
			{
				return caracter == '/' || caracter == '\\';
			}

			inline size_t ultimo_separador(const stringview& ruta)
			{
				for (size_t i = ruta.len(); i > 0; --i)
					if (es_separador(ruta[i - 1])) return i - 1;
				return no_encontrado;
			}

			inline size_t ultimo_punto(const stringview& ruta)
			{
				const size_t separador = ultimo_separador(ruta);
				const size_t inicio = separador == no_encontrado ? 0 : separador + 1;
				const size_t longitudNombre = ruta.len() - inicio;
				if ((longitudNombre == 1 && ruta[inicio] == '.') ||
					(longitudNombre == 2 && ruta[inicio] == '.' && ruta[inicio + 1] == '.'))
					return no_encontrado;
				for (size_t i = ruta.len(); i > inicio; --i) {
					const size_t posicion = i - 1;
					if (posicion > inicio && ruta[posicion] == '.') return posicion;
				}
				return no_encontrado;
			}

			inline string copiar(const stringview& vista)
			{
				string resultado;
				resultado.append(vista.c_str(), vista.len());
				return resultado;
			}
		}

		string obtener_extension(const stringview& ruta)
		{
			const size_t punto = detalle::ultimo_punto(ruta);
			if (punto == detalle::no_encontrado) return string("");
			string resultado;
			resultado.append(ruta.c_str() + punto, ruta.len() - punto);
			return resultado;
		}

		bool tiene_extension(const stringview& ruta)
		{
			return detalle::ultimo_punto(ruta) != detalle::no_encontrado;
		}

		string cambiar_extension(const stringview& ruta, const stringview& extension)
		{
			const size_t punto = detalle::ultimo_punto(ruta);
			string resultado;

			if (punto == detalle::no_encontrado) {
				resultado.append(ruta.c_str(), ruta.len());
				if (extension.len() == 0 || extension[0] != '.') resultado.append('.');
				resultado.append(extension.c_str(), extension.len());
				return resultado;
			}

			resultado.append(ruta.c_str(), punto + 1);
			if (extension.len() > 0 && extension[0] == '.')
				resultado.append(extension.c_str() + 1, extension.len() - 1);
			else
				resultado.append(extension.c_str(), extension.len());

			return resultado;
		}

		string quitar_extension(const stringview& ruta)
		{
			const size_t punto = detalle::ultimo_punto(ruta);
			if (punto == detalle::no_encontrado) return detalle::copiar(ruta);
			string resultado;
			resultado.append(ruta.c_str(), punto);
			return resultado;
		}

		string unir(const stringview& rutaA, const stringview& rutaB)
		{
			if (rutaA.len() == 0) return detalle::copiar(rutaB);
			if (rutaB.len() == 0) return detalle::copiar(rutaA);

			string resultado;
			resultado.append(rutaA.c_str(), rutaA.len());

			const char finalA = rutaA[rutaA.len() - 1];
			if (!detalle::es_separador(finalA)) resultado.append('/');

			size_t inicioB = 0;
			if (detalle::es_separador(rutaB[0])) inicioB = 1;
			resultado.append(rutaB.c_str() + inicioB, rutaB.len() - inicioB);
			return resultado;
		}

		bool iguales(const stringview& rutaA, const stringview& rutaB, bool sensibleMayusculas)
		{
			if (rutaA.len() != rutaB.len()) return false;

			for (size_t i = 0; i < rutaA.len(); ++i) {
				const char a = rutaA[i];
				const char b = rutaB[i];

				if (detalle::es_separador(a) && detalle::es_separador(b)) continue;

				const unsigned char ca = static_cast<unsigned char>(a);
				const unsigned char cb = static_cast<unsigned char>(b);
				if (sensibleMayusculas) {
					if (ca != cb) return false;
				}
				else if (std::tolower(ca) != std::tolower(cb)) {
					return false;
				}
			}
			return true;
		}

		string obtener_directorio(const stringview& ruta)
		{
			const size_t separador = detalle::ultimo_separador(ruta);
			if (separador == detalle::no_encontrado) return string("");
			string resultado;
			resultado.append(ruta.c_str(), separador + 1);
			return resultado;
		}

		string obtener_nombre_archivo(const stringview& ruta)
		{
			const size_t separador = detalle::ultimo_separador(ruta);
			const size_t inicio = separador == detalle::no_encontrado ? 0 : separador + 1;
			string resultado;
			resultado.append(ruta.c_str() + inicio, ruta.len() - inicio);
			return resultado;
		}

		string obtener_nombre_sin_extension(const stringview& ruta)
		{
			const size_t separador = detalle::ultimo_separador(ruta);
			const size_t inicio = separador == detalle::no_encontrado ? 0 : separador + 1;
			const size_t punto = detalle::ultimo_punto(ruta);
			const size_t fin = punto == detalle::no_encontrado ? ruta.len() : punto;

			string resultado;
			resultado.append(ruta.c_str() + inicio, fin - inicio);
			return resultado;
		}
	}
}

#endif // P2_IMPL
