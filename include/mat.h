#pragma once
#include <vector>
#include <initializer_list>
#include <stdexcept>
#include "vec.h"
#include "Vertex.h"

template<typename T, int M, int N>
class mat
{
public:
	constexpr mat() : m_data{} {};
	constexpr mat(std::initializer_list<T> list);

	static constexpr mat<T, M, N> zero();
	static constexpr mat<T, M, N> identity();
	static mat<T, 3, 3> covariance(std::vector<Vertex> vertices);
	static mat<T, 3, 3> getEigenvectors(mat<T, M, N> input);

	constexpr mat<T, M, N> operator*(T scalar) const;

	template<int P>
	constexpr mat<T, M, P> operator*(const mat<T, N, P>& rhs) const;

	constexpr const float* data() const noexcept { return m_data; }

private:
	float m_data[M * N];

	constexpr float& at(int row, int col) { return m_data[col * M + row]; }
	constexpr float at(int row, int col) const { return m_data[col * M + row]; }
};

template<typename T, int M, int N>
constexpr mat<T, M, N>::mat(std::initializer_list<T> list)
{
	if (list.size() != M * N)
		throw std::runtime_error("Initializer list size mismatch");

	int i = 0;
	for (T v : list)
		m_data[i++] = v;
}

template<typename T, int M, int N>
constexpr mat<T, M, N> mat<T, M, N>::zero()
{
	mat<T, M, N> result;
	for (int i = 0; i < M * N; i++)
		result.m_data[i] = static_cast<T>(0);
	return result;
}

template<typename T, int M, int N>
constexpr mat<T, M, N> mat<T, M, N>::identity()
{
	mat<T, M, N> result;

	if (M != N)
		return zero();

	for (int i = 0; i < M * N; i++)
		result.m_data[i] = (i % (M + 1) == 0) ? static_cast<T>(1) : static_cast<T>(0);

	return result;
}

template<typename T, int M, int N>
mat<T, 3, 3> mat<T, M, N>::covariance(std::vector<Vertex> vertices)
{
	mat<T, 3, 3> result;

	for (int row = 0; row < 3; row++) {
		for (int col = 0; col < 3; col++) {
			for (int i = 0; i < vertices.size() - 1; i++) {
				result.at(row, col) = vertices[i].position[row] * vertices[i].position[col];
			}
		}
	}

	return result;
}

template<typename T, int M, int N>
mat<T, 3, 3> mat<T, M, N>::getEigenvectors(mat<T, M, N> input)
{
	mat<T, 3, 3> result;

	return result;
}

template<typename T, int M, int N>
constexpr mat<T, M, N> mat<T, M, N>::operator*(T scalar) const
{
	mat<T, M, N> result;
	for (int i = 0; i < M * N; i++)
		result.m_data[i] = m_data[i] * scalar;
	return result;
}

template<typename T, int M, int N>
template<int P>
constexpr mat<T, M, P> mat<T, M, N>::operator*(const mat<T, N, P>& rhs) const
{
	mat<T, M, P> result = mat<T, M, P>::zero();

	for (int col = 0; col < P; col++)
	{
		for (int row = 0; row < M; row++)
		{
			T sum = static_cast<T>(0);

			for (int i = 0; i < N; i++)
				sum += at(row, i) * rhs.at(i, col);

			result.at(row, col) = sum;
		}
	}

	return result;
}
