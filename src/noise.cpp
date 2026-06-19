#include "noise.h"

Noise::Noise(float per, int oct, int seed)
{
	persistence = per;
	octaves = oct;

	srand((unsigned int)time(NULL));
	seed = seed + rand() % 100;

	seed1 = seed * 3;
	seed2 = seed * 7;
}

float Noise::noise_1(int x)
{
	int n = x;
	n = (n << 13) ^ n;
	float noise = 1.0 - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0;
	return noise;
}

float Noise::noise_2(int x, int y)
{
	int n = x + y * seed1;
	n = (n << 13) ^ n;
	float noise = 1.0 - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0;
	return noise;
}

float Noise::noise_3(int x, int y, int z)
{
	int n = x + y * seed1 + z * seed2;
	n = (n << 13) ^ n;
	float noise = 1.0 - ((n * (n * n * 15731 + 789221) + 1376312589) & 0x7fffffff) / 1073741824.0;
	return noise;
}

float Noise::smooth_noise_1(int x)
{
	float edges = (noise_1(x - 1) + noise_1(x + 1)) * 0.25;
	float center = noise_1(x) * 0.5;

	return center + edges;
}

float Noise::smooth_noise_2(int x, int y)
{
	float corners = (noise_2(x - 1, y - 1) + noise_2(x + 1, y - 1) +
		noise_2(x - 1, y + 1) + noise_2(x + 1, y + 1)) * 0.0625;
	float edges = (noise_2(x - 1, y) + noise_2(x + 1, y) + noise_2(x, y - 1) + noise_2(x, y + 1)) * 0.125;
	float center = noise_2(x, y) * 0.25;

	return corners + edges + center;
}

float Noise::smooth_noise_3(int x, int y, int z)
{
	float corners = (noise_3(x + 1, y + 1, z + 1) + noise_3(x + 1, y + 1, z - 1) +
		noise_3(x + 1, y - 1, z + 1) + noise_3(x + 1, y - 1, z - 1) +
		noise_3(x - 1, y + 1, z + 1) + noise_3(x - 1, y + 1, z - 1) +
		noise_3(x - 1, y - 1, z + 1) + noise_3(x - 1, y - 1, z - 1)) * 0.015625;
	float edges = (noise_3(x + 1, y + 1, z) + noise_3(x + 1, y - 1, z) +
		noise_3(x - 1, y + 1, z) + noise_3(x - 1, y - 1, z) +
		noise_3(x, y + 1, z + 1) + noise_3(x, y + 1, z - 1) +
		noise_3(x, y - 1, z + 1) + noise_3(x, y - 1, z - 1) +
		noise_3(x + 1, y, z + 1) + noise_3(x + 1, y, z - 1) +
		noise_3(x - 1, y, z + 1) + noise_3(x - 1, y, z - 1)) * 0.03125;
	float faces = (noise_3(x + 1, y, z) + noise_3(x - 1, y, z) + noise_3(x, y + 1, z) +
		noise_3(x, y - 1, z) + noise_3(x, y, z + 1) + noise_3(x, y, z - 1)) * 0.0625;
	float center = noise_3(x, y, z) * 0.125;

	return corners + edges + faces + center;
}

float Noise::linear_interpolate(float a, float b, float x)
{
	return a * (1 - x) + b * x;
}

float Noise::cosine_interpolate(float a, float b, float x)
{
	float ft = x * 3.14159265358979323846;
	float f = (1 - cos(ft)) * 0.5;

	return a * (1 - f) + b * f;
}

float Noise::cubic_interpolate(float v0, float v1, float v2, float v3, float x)
{
	float p = (v3 - v2) - (v0 - v1);
	float q = (v0 - v1) - p;
	float r = v2 - v0;
	float s = v1;

	return p * x * x * x + q * x * x + r * x + s;
}

float Noise::interpolate_noise_1(float x)
{
	int i_x = int(x);
	float f_x = x - i_x;

	float u[2];
	u[0] = smooth_noise_1(i_x);
	u[1] = smooth_noise_1(i_x + 1);

	return cosine_interpolate(u[0], u[1], f_x);
}

float Noise::interpolate_noise_2(float x, float y)
{
	int i_x = int(x);
	int i_y = int(y);
	float f_x = x - i_x;
	float f_y = y - i_y;

	float u[4], v[2];
	u[0] = smooth_noise_2(i_x, i_y);
	u[1] = smooth_noise_2(i_x + 1, i_y);
	u[2] = smooth_noise_2(i_x, i_y + 1);
	u[3] = smooth_noise_2(i_x + 1, i_y + 1);

	v[0] = cosine_interpolate(u[0], u[1], f_x);
	v[1] = cosine_interpolate(u[2], u[3], f_x);

	return cosine_interpolate(v[0], v[1], f_y);
}

float Noise::interpolate_noise_3(float x, float y, float z)
{
	int i_x = int(x);
	int i_y = int(y);
	int i_z = int(z);
	float f_x = x - i_x;
	float f_y = y - i_y;
	float f_z = z - i_z;

	float u[8], v[4], w[2];
	u[0] = smooth_noise_3(i_x, i_y, i_z);
	u[1] = smooth_noise_3(i_x + 1, i_y, i_z);
	u[2] = smooth_noise_3(i_x, i_y + 1, i_z);
	u[3] = smooth_noise_3(i_x + 1, i_y + 1, i_z);
	u[4] = smooth_noise_3(i_x, i_y, i_z + 1);
	u[5] = smooth_noise_3(i_x + 1, i_y, i_z + 1);
	u[6] = smooth_noise_3(i_x, i_y + 1, i_z + 1);
	u[7] = smooth_noise_3(i_x + 1, i_y + 1, i_z + 1);

	v[0] = cosine_interpolate(u[0], u[1], f_x);
	v[1] = cosine_interpolate(u[2], u[3], f_x);
	v[2] = cosine_interpolate(u[4], u[5], f_x);
	v[3] = cosine_interpolate(u[6], u[7], f_x);

	w[0] = cosine_interpolate(v[0], v[1], f_y);
	w[1] = cosine_interpolate(v[2], v[3], f_y);

	return cosine_interpolate(w[0], w[1], f_z);
}

float Noise::perlin_noise_1(float x)
{
	float total = 0;
	float p = persistence;
	int n = octaves - 1;
	float frequency, amplitude;

	for (int ii = 0; ii < n; ii++) {
		frequency = powf(2, ii);
		amplitude = powf(p, ii);

		total = total + interpolate_noise_1(x * frequency) * amplitude;
	}

	if (total < 0) total = total + 1.0;
	if (total > 1) total = total - 1.0;

	return total;
}

float Noise::perlin_noise_2(float x, float y)
{
	float total = 0;
	float p = persistence;
	int n = octaves - 1;
	float frequency, amplitude;

	for (int ii = 0; ii < n; ii++) {
		frequency = powf(2, ii);
		amplitude = powf(p, ii);

		total = total + interpolate_noise_2(x * frequency, y * frequency) * amplitude;
	}

	if (total < 0) total = total + 1.0;
	if (total > 1) total = total - 1.0;

	return total;
}

float Noise::perlin_noise_3(float x, float y, float z)
{
	float total = 0;
	float p = persistence;
	int n = octaves - 1;
	float frequency, amplitude;

	for (int ii = 0; ii < n; ii++) {
		frequency = powf(2, ii);
		amplitude = powf(p, ii);

		total = total + interpolate_noise_3(x * frequency, y * frequency, z * frequency) * amplitude;
	}

	if (total < 0) total = total + 1.0;
	if (total > 1) total = total - 1.0;

	return total;
}

GaussianNoise::GaussianNoise(double sigma, unsigned int seed)
	: sigma(sigma), generator(seed), normal_dist(0.0, 1.0) {
}

double GaussianNoise::gaussian_base(double x, double y, double z) {
	double dist_squared = x * x + y * y + z * z;
	double exponent = -dist_squared / (2.0 * sigma * sigma);
	return std::exp(exponent);
}

double GaussianNoise::hash(double x, double y, double z) {
	// Создаем детерминированное "случайное" число на основе координат
	double h = std::sin(x * 12.9898 + y * 78.233 + z * 45.164) * 43758.5453;
	h = h - std::floor(h);
	return h;
}

double GaussianNoise::smoothstep(double t) {
	// Гладкая интерполяционная функция (Hermite)
	t = std::max(0.0, std::min(1.0, t));
	return t * t * (3.0 - 2.0 * t);
}

double GaussianNoise::value_noise_smooth(double x, double y, double z) {
	// Получаем координаты сетки
	int xi = static_cast<int>(std::floor(x));
	int yi = static_cast<int>(std::floor(y));
	int zi = static_cast<int>(std::floor(z));

	// Получаем дробную часть
	double xf = x - xi;
	double yf = y - yi;
	double zf = z - zi;

	// Генерируем случайные значения в вершинах куба
	double v000 = hash(xi, yi, zi);
	double v100 = hash(xi + 1, yi, zi);
	double v010 = hash(xi, yi + 1, zi);
	double v110 = hash(xi + 1, yi + 1, zi);
	double v001 = hash(xi, yi, zi + 1);
	double v101 = hash(xi + 1, yi, zi + 1);
	double v011 = hash(xi, yi + 1, zi + 1);
	double v111 = hash(xi + 1, yi + 1, zi + 1);

	// Гладкая интерполяция
	double u = smoothstep(xf);
	double v = smoothstep(yf);
	double w = smoothstep(zf);

	// Интерполируем по Z
	double v00 = v000 * (1.0 - u) + v100 * u;
	double v10 = v010 * (1.0 - u) + v110 * u;
	double v01 = v001 * (1.0 - u) + v101 * u;
	double v11 = v011 * (1.0 - u) + v111 * u;

	// Интерполируем по Y
	double v0 = v00 * (1.0 - v) + v10 * v;
	double v1 = v01 * (1.0 - v) + v11 * v;

	// Интерполируем по X
	double result = v0 * (1.0 - w) + v1 * w;

	return result;
}

double GaussianNoise::gaussian_cloud(double x, double y, double z, int octaves, double persistence) {
	// Многоктавный однородный шум
	double result = 0.0;
	double amplitude = 1.0;
	double frequency = 1.0;
	double max_amplitude = 0.0;

	for (int i = 0; i < octaves; i++) {
		double noise = value_noise_smooth(x * frequency * 3.0, y * frequency * 3.0, z * frequency * 3.0);
		result += noise * amplitude;
		max_amplitude += amplitude;

		amplitude *= persistence;
		frequency *= 2.0;
	}

	result /= max_amplitude;

	// Применяем базовый Гауссиан как модулятор формы
	double gaussian = gaussian_base(x, y, z);

	// Комбинируем: Гауссиан определяет форму, шум добавляет естественные детали
	double cloud = result * gaussian;

	// Мягкий порог для исключения совсем маленьких значений
	double threshold = 0.15;
	cloud = cloud - threshold;
	if (cloud < 0.0) cloud = 0.0;

	return cloud;
}

double GaussianNoise::get_sigma() const {
	return sigma;
}