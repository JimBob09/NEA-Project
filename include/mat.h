#pragma once
#include <algorithm>
#include <vector>
#include <initializer_list>
#include <stdexcept>
#include <span>
#include "vec.h"

template<typename T, int M, int N>
class mat
{
public:
	constexpr mat() : m_data{} {};
	constexpr mat(std::initializer_list<T> list);

	static constexpr mat<T, M, N> zero();
	static constexpr mat<T, M, N> identity();

    constexpr T determinant() const requires (M == 3 && N == 3);
	static mat<T, 3, 3> covariance(const std::span<vec<T, 3>> points) requires (M == 3 && N == 3);
	static mat<T, 3, 3> getEigenvectors(const mat<T, M, N>& input) requires (M == 3 && N == 3);

    mat<T, N, M> transpose() const;

	constexpr mat<T, M, N> operator*(T scalar) const;
    constexpr vec<T, M> operator*(const vec<T, N>& rhs) const;

	template<int P>
	constexpr mat<T, M, P> operator*(const mat<T, N, P>& rhs) const;

	constexpr const T* data() const noexcept { return m_data; }

    constexpr vec<T, N> getRow(int row) const;
    constexpr vec<T, M> getCol(int col) const;

    constexpr void setRow(int row, const vec<T, N>& vec);
    constexpr void setCol(int col, const vec<T, M>& vec);

	constexpr T& at(int row, int col) { return m_data[col * M + row]; }
	constexpr T at(int row, int col) const { return m_data[col * M + row]; }

private:
	T m_data[M * N];

    template<typename U, int A, int B> friend class mat;
};

using mat3 = mat<float, 3, 3>;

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
constexpr T mat<T, M, N>::determinant() const requires (M == 3 && N == 3)
{
    return at(0, 0) * (at(1, 1) * at(2, 2) - at(1, 2) * at(2, 1))
	     - at(0, 1) * (at(1, 0) * at(2, 2) - at(1, 2) * at(2, 0))
	     + at(0, 2) * (at(1, 0) * at(2, 1) - at(1, 1) * at(2, 0));}

template<typename T, int M, int N>
mat<T, 3, 3> mat<T, M, N>::covariance(const std::span<vec<T, 3>> points) requires (M == 3 && N == 3)
{
	mat<T, 3, 3> result;

	for (int row = 0; row < 3; row++) {
		for (int col = 0; col < 3; col++) {
			for (int i = 0; i < points.size(); i++) {
				result.at(row, col) += points[i][row] * points[i][col];
			}
		}
	}

	return result;
}

template<typename T, int M, int N>
mat<T, 3, 3> mat<T, M, N>::getEigenvectors(const mat<T, M, N>& input) requires (M == 3 && N == 3)
{
	mat<T, 3, 3> values = input;
    mat<T, 3, 3> vectors = mat<T, 3, 3>::identity();
    
    T sum = input.at(0, 1) * input.at(0, 1)
            + input.at(0, 2) * input.at(0, 2)
            + input.at(1, 2) * input.at(1, 2);

    int maxSweeps = 50;
    T epsilon = static_cast<T>(1e-10);

    std::vector<int> p {0, 0, 1};
    std::vector<int> q {1, 2, 2};

    int sweeps = 0;

    while (sum > epsilon && sweeps < maxSweeps) {
        for (int i = 0; i < 3; i++) {
            if (std::abs(values.at(p[i], q[i])) < epsilon) {
                continue;
            }

            T tau = (values.at(q[i], q[i]) - values.at(p[i], p[i])) / (2 * values.at(p[i], q[i]));
            T tan = (tau >= 0) ? 1 / (tau + std::sqrt(1 + tau * tau))
                               : -1 / (-tau + std::sqrt(1 + tau * tau));
            T cos = 1 / std::sqrt(1 + tan * tan);
            T sin = tan * cos;

            values.at(p[i], p[i]) -= tan * values.at(p[i], q[i]);
            values.at(q[i], q[i]) += tan * values.at(p[i], q[i]);

            values.at(p[i], q[i]) = values.at(q[i], p[i]) = 0;

            int k = 3 - p[i] - q[i];
            T kp = values.at(k, p[i]); 
            T kq = values.at(k, q[i]);

            values.at(k, p[i]) = values.at(p[i], k) = cos * kp - sin * kq;
            values.at(k, q[i]) = values.at(q[i], k) = sin * kp + cos * kq;
            
            for (int r = 0; r < 3; ++r) {
                T kp = vectors.at(r, p[i]);
                T kq = vectors.at(r, q[i]);

                vectors.at(r, p[i]) = cos * kp - sin * kq;
                vectors.at(r, q[i]) = sin * kp + cos * kq;
            }
        }

        sweeps++;
        sum = values.at(0, 1) * values.at(0, 1)
            + values.at(0, 2) * values.at(0, 2)
            + values.at(1, 2) * values.at(1, 2);
    }

    std::pair<T, vec<T, 3>> pairs[3] = {
        { values.at(0, 0), vectors.getCol(0) },
        { values.at(1, 1), vectors.getCol(1) },
        { values.at(2, 2), vectors.getCol(2) }
    };

    std::sort(pairs, pairs + 3, [](const auto& a, const auto& b) { return a.first > b.first; });

    mat<T, 3, 3> result;
    for (int i = 0; i < 3; i++) {
        result.setCol(i, pairs[i].second.normalise());
    }

    if (result.determinant() < 0) {
        result.setCol(2, -result.getCol(2));
    }

    return result;
}

template<typename T, int M, int N>
mat<T, N, M> mat<T, M, N>::transpose() const
{
    mat<T, N, M> result;
    for (int row = 0; row < M; row++) {
        for (int col = 0; col < N; col++) {
            result.at(col, row) = at(row, col);
        }
    }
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
constexpr vec<T, M> mat<T, M, N>::operator*(const vec<T, N>& rhs) const
{
    vec<T, M> result;
    for (int row = 0; row < M; row++) {
        T res = 0;
        for (int col = 0; col < N; col++) {
            res += at(row, col) * rhs[col];
        }
        result[row] = res;
    }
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

template<typename T, int M, int N>
constexpr vec<T, N> mat<T, M, N>::getRow(int row) const {
    vec<T, N> result;
    for (int col = 0; col < N; col++)
    {
        result[col] = at(row, col);
    }
    return result;
} 

template<typename T, int M, int N>
constexpr vec<T, M> mat<T, M, N>::getCol(int col) const {
    vec<T, M> result;
    for (int row = 0; row < M; row++)
    {
        result[row] = at(row, col);
    }
    return result;
} 

template<typename T, int M, int N>
constexpr void mat<T, M, N>::setRow(int row, const vec<T, N>& vec)
{
    for (int i = 0; i < N; i++) {
        at(row, i) = vec[i];
    }
}

template<typename T, int M, int N>
constexpr void mat<T, M, N>::setCol(int col, const vec<T, M>& vec)
{
    for (int i = 0; i < M; i++) {
        at(i, col) = vec[i];
    }
}
