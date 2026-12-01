#pragma once

#include <functional>
#include <type_traits>
#include <utility>

namespace p2
{
	namespace detalle
	{
		template<typename T>
		struct es_std_function : std::false_type {};

		template<typename TResult, typename... TArgs>
		struct es_std_function<std::function<TResult(TArgs...)>> : std::true_type {};

		template<typename TResult, typename... TArgs>
		struct func_base
		{
			virtual TResult ejecutar(TArgs... argumentos) = 0;
			virtual func_base* clonar() const = 0;
			virtual ~func_base() = default;
		};

		template<typename TFunc, typename TResult, typename... TArgs>
		class func_modelo final : public func_base<TResult, TArgs...>
		{
		private:
			TFunc m_funcion;

		public:
			template<typename T>
			explicit func_modelo(T&& funcion) : m_funcion(std::forward<T>(funcion)) {}

			TResult ejecutar(TArgs... argumentos) override
			{
				if constexpr (std::is_void_v<TResult>) {
					std::invoke(m_funcion, std::forward<TArgs>(argumentos)...);
				}
				else {
					return std::invoke(m_funcion, std::forward<TArgs>(argumentos)...);
				}
			}

			func_base<TResult, TArgs...>* clonar() const override
			{
				return new func_modelo(m_funcion);
			}
		};
	}

	/// Contenedor de función con borrado de tipo y soporte para funciones capturantes.
	template<typename TFirma>
	class func;

	template<typename TResult, typename... TArgs>
	class func<TResult(TArgs...)>
	{
	private:
		using base_type = detalle::func_base<TResult, TArgs...>;
		base_type* m_funcion;

		void liberar() noexcept
		{
			delete m_funcion;
			m_funcion = nullptr;
		}

		template<typename TFunc>
		using tipo_funcion = std::decay_t<TFunc>;

		template<typename TFunc>
		base_type* crear(TFunc&& funcion)
		{
			using almacenada = tipo_funcion<TFunc>;
			if constexpr (std::is_pointer_v<almacenada> && !std::is_function_v<std::remove_reference_t<TFunc>>) {
				const almacenada puntero = funcion;
				if (puntero == nullptr) return nullptr;
			}
			else if constexpr (std::is_member_function_pointer_v<almacenada>) {
				const almacenada puntero = funcion;
				if (puntero == nullptr) return nullptr;
			}
			else if constexpr (detalle::es_std_function<almacenada>::value) {
				if (!funcion) return nullptr;
			}
			return new detalle::func_modelo<almacenada, TResult, TArgs...>(std::forward<TFunc>(funcion));
		}

	public:
		func() noexcept : m_funcion(nullptr) {}
		func(std::nullptr_t) noexcept : m_funcion(nullptr) {}

		template<typename TFunc, typename TAlmacenada = tipo_funcion<TFunc>,
			typename = std::enable_if_t<!std::is_same_v<TAlmacenada, func> &&
				std::is_copy_constructible_v<TAlmacenada> &&
				std::is_invocable_r_v<TResult, TAlmacenada&, TArgs...>>>
		func(TFunc&& funcion) : m_funcion(crear(std::forward<TFunc>(funcion))) {}

		func(const func& otra) : m_funcion(otra.m_funcion != nullptr ? otra.m_funcion->clonar() : nullptr) {}

		func(func&& otra) noexcept : m_funcion(otra.m_funcion)
		{
			otra.m_funcion = nullptr;
		}

		~func() { liberar(); }

		func& operator=(const func& otra)
		{
			if (this == &otra) return *this;
			base_type* copia = otra.m_funcion != nullptr ? otra.m_funcion->clonar() : nullptr;
			liberar();
			m_funcion = copia;
			return *this;
		}

		func& operator=(func&& otra) noexcept
		{
			if (this == &otra) return *this;
			liberar();
			m_funcion = otra.m_funcion;
			otra.m_funcion = nullptr;
			return *this;
		}

		func& operator=(std::nullptr_t) noexcept
		{
			liberar();
			return *this;
		}

		template<typename TFunc, typename TAlmacenada = tipo_funcion<TFunc>,
			typename = std::enable_if_t<!std::is_same_v<TAlmacenada, func> &&
				std::is_copy_constructible_v<TAlmacenada> &&
				std::is_invocable_r_v<TResult, TAlmacenada&, TArgs...>>>
		func& operator=(TFunc&& funcion)
		{
			base_type* nueva = crear(std::forward<TFunc>(funcion));
			liberar();
			m_funcion = nueva;
			return *this;
		}

		explicit operator bool() const noexcept { return m_funcion != nullptr; }
		bool operator==(std::nullptr_t) const noexcept { return m_funcion == nullptr; }
		bool operator!=(std::nullptr_t) const noexcept { return m_funcion != nullptr; }

		TResult operator()(TArgs... argumentos) const
		{
			if (m_funcion == nullptr) {
				if constexpr (std::is_void_v<TResult>) return;
				else if constexpr (std::is_default_constructible_v<TResult>) return TResult{};
				else throw std::bad_function_call();
			}

			if constexpr (std::is_void_v<TResult>) {
				m_funcion->ejecutar(std::forward<TArgs>(argumentos)...);
			}
			else {
				return m_funcion->ejecutar(std::forward<TArgs>(argumentos)...);
			}
		}
	};
}
