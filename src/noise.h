#pragma once

#include <math.h>
#include <time.h>
#include <stdlib.h>
#include <random>

class Noise
{
public:
	Noise() { persistence = 0.5; octaves = 5; seed1 = 57, seed2 = 131; }
	~Noise() { }
	Noise(float persistence, int octaves, int seed);

	float perlin_noise_1(float x);
	float perlin_noise_2(float x, float y);
	float perlin_noise_3(float x, float y, float z);

private:
	float noise_1(int x);
	float noise_2(int x, int y);
	float noise_3(int x, int y, int z);

	float smooth_noise_1(int x);
	float smooth_noise_2(int x, int y);
	float smooth_noise_3(int x, int y, int z);

	float linear_interpolate(float a, float b, float x);
	float cosine_interpolate(float a, float b, float x);
	float cubic_interpolate(float v0, float v1, float v2, float v3, float x);

	float interpolate_noise_1(float x);
	float interpolate_noise_2(float x, float y);
	float interpolate_noise_3(float x, float y, float z);

	float persistence;
	int octaves;
	int seed1, seed2;
};

class GaussianNoise {
private:
    std::mt19937 generator;
    std::normal_distribution<double> normal_dist;
    double sigma;

    /**
     * Генерирует простой Гауссиан
     */
    double gaussian_base(double x, double y, double z);

    /**
     * Hash функция для детерминированного случайного числа
     */
    double hash(double x, double y, double z);

    /**
     * Интерполяция между значениями (гладкая функция)
     */
    double smoothstep(double t);

    /**
     * Улучшенный value noise с интерполяцией (более однородный)
     */
    double value_noise_smooth(double x, double y, double z);

public:
    /**
     * Конструктор для инициализации Гауссова шума
     * @param sigma Стандартное отклонение Гауссова распределения
     * @param seed Seed для генератора случайных чисел
     */
    GaussianNoise(double sigma, unsigned int seed);

    /**
     * Генерирует многоктавное Гауссово распределение для облачной формы (однородное)
     * @param x, y, z Нормализованные координаты относительно центра
     * @param octaves Количество октав для деталей (3-4 рекомендуется)
     * @param persistence Затухание амплитуды между октавами (0.4-0.6)
     * @return Значение от 0 до 1
     */
    double gaussian_cloud(double x, double y, double z, int octaves = 3, double persistence = 0.5);

    double get_sigma() const;
};

