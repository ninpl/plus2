#pragma once

#include <atomic>
#include <cassert>
#include <cstddef>
#include <limits>

namespace p2
{
	/// Puntero compartido con destrucción automática al liberar la última referencia.
	template<typename T>
	class ref
	{
	private:
		T* m_ptr;
		std::atomic<size_t>* m_count;

	public:
		ref() noexcept : m_ptr(nullptr), m_count(nullptr) {}
		ref(T* ptr) : m_ptr(nullptr), m_count(nullptr) { reset(ptr); }

		ref(const ref& otra) noexcept : m_ptr(otra.m_ptr), m_count(otra.m_count)
		{
			addref();
		}

		ref(ref&& otra) noexcept : m_ptr(otra.m_ptr), m_count(otra.m_count)
		{
			otra.m_ptr = nullptr;
			otra.m_count = nullptr;
		}

		~ref() { release(); }

		ref& operator=(T* ptr)
		{
			reset(ptr);
			return *this;
		}

		ref& operator=(const ref& otra) noexcept
		{
			if (this == &otra) return *this;
			if (otra.m_count != nullptr) otra.m_count->fetch_add(1, std::memory_order_relaxed);
			release();
			m_ptr = otra.m_ptr;
			m_count = otra.m_count;
			return *this;
		}

		ref& operator=(ref&& otra) noexcept
		{
			if (this == &otra) return *this;
			release();
			m_ptr = otra.m_ptr;
			m_count = otra.m_count;
			otra.m_ptr = nullptr;
			otra.m_count = nullptr;
			return *this;
		}

		void reset(T* ptr = nullptr)
		{
			if (ptr == m_ptr) return;

			std::atomic<size_t>* nuevoContador = nullptr;
			if (ptr != nullptr) {
				try {
					nuevoContador = new std::atomic<size_t>(1);
				}
				catch (...) {
					delete ptr;
					throw;
				}
			}

			release();
			m_ptr = ptr;
			m_count = nuevoContador;
		}

		int count() const
		{
			if (m_count == nullptr) return 0;
			const size_t cantidad = m_count->load(std::memory_order_acquire);
			return cantidad > static_cast<size_t>((std::numeric_limits<int>::max)())
				? (std::numeric_limits<int>::max)()
				: static_cast<int>(cantidad);
		}

		size_t use_count() const
		{
			return m_count != nullptr ? m_count->load(std::memory_order_acquire) : 0;
		}

		T* ptr() { return m_ptr; }
		const T* ptr() const { return m_ptr; }
		T* get() { return m_ptr; }
		const T* get() const { return m_ptr; }

		bool unique() const { return use_count() == 1; }
		explicit operator bool() const { return m_ptr != nullptr; }
		operator T*() { return m_ptr; }
		operator const T*() const { return m_ptr; }

		T* operator->() { assert(m_ptr != nullptr); return m_ptr; }
		const T* operator->() const { assert(m_ptr != nullptr); return m_ptr; }
		T& operator*() { assert(m_ptr != nullptr); return *m_ptr; }
		const T& operator*() const { assert(m_ptr != nullptr); return *m_ptr; }

		bool operator==(const T* ptr) const { return m_ptr == ptr; }
		bool operator!=(const T* ptr) const { return m_ptr != ptr; }

#if !defined(P2_REF_PUBLIC_MANUAL_COUNTING)
	private:
#endif
		void addref() noexcept
		{
			if (m_count != nullptr) m_count->fetch_add(1, std::memory_order_relaxed);
		}

		void release() noexcept
		{
			T* ptrAnterior = m_ptr;
			std::atomic<size_t>* contadorAnterior = m_count;
			m_ptr = nullptr;
			m_count = nullptr;

			if (contadorAnterior != nullptr && contadorAnterior->fetch_sub(1, std::memory_order_acq_rel) == 1) {
				delete ptrAnterior;
				delete contadorAnterior;
			}
		}
	};
}
