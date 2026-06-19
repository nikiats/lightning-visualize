#include "voxelgrid.h"

VoxelGrid::VoxelGrid()
{
	voxel_size = 0.0;
	x_count = 0;
	y_count = 0;
	z_count = 0;
	default_density = 0.0;
	transmissivity_count = 0;
	default_transmissivity = 0.0;
}

VoxelGrid::VoxelGrid(double size, int x, int y, int z, double d, int transmissivity_count, double default_transmissivity)
{
	voxel_size = size;
	x_count = x;
	y_count = y;
	z_count = z;
	default_density = d;
	this->transmissivity_count = transmissivity_count;
	this->default_transmissivity = default_transmissivity;

	for (int kk = 0; kk < z_count; kk++) {
		for (int jj = 0; jj < y_count; jj++) {
			for (int ii = 0; ii < x_count; ii++) {
				Voxel* voxel = new Voxel();
				voxel->density = default_density;
				voxel->transmissivity = std::vector<double>(transmissivity_count, default_transmissivity);
				voxel_grid.push_back(voxel);
			}
		}
	}

	mat4 mat;
	mat[0][0] = (double)x_count * voxel_size; mat[0][1] = 0; mat[0][2] = 0; mat[0][3] = (double)x_count * voxel_size * 0.5;
	mat[1][0] = 0; mat[1][1] = (double)y_count * voxel_size; mat[1][2] = 0; mat[1][3] = (double)y_count * voxel_size * 0.5;
	mat[2][0] = 0; mat[2][1] = 0; mat[2][2] = (double)z_count * voxel_size; mat[2][3] = (double)z_count * voxel_size * 0.5;
	mat[3][0] = 0; mat[3][1] = 0; mat[3][2] = 0; mat[3][3] = 1;
	t_inv = mat.inverse();
	mat4 tstar = mat;
	tstar[0][3] = 0.0; tstar[1][3] = 0.0; tstar[2][3] = 0.0;
	tstar_inv = tstar.inverse();
}

VoxelGrid::VoxelGrid(string filename, int transmissivity_count, double default_transmissivity)
{
	this->transmissivity_count = transmissivity_count;
	this->default_transmissivity = default_transmissivity;

	string line;
	ifstream infile(filename.c_str());
	if (infile.fail()) {
		cout << "Failed to open file!" << endl;
		return;
	}

	getline(infile, line);
	voxel_size = atof(line.c_str());
	getline(infile, line);
	stringstream ssrc(line); ssrc >> x_count >> y_count >> z_count;
	getline(infile, line);
	default_density = atof(line.c_str());

	while (!infile.eof()) {
		getline(infile, line);
		if (line.empty()) break;
		Voxel* voxel = new Voxel();
		voxel->density = atof(line.c_str());
		voxel->transmissivity = std::vector<double>(transmissivity_count, default_transmissivity);
		voxel_grid.push_back(voxel);
	}

	infile.close();

	mat4 mat;
	mat[0][0] = (double)x_count * voxel_size; mat[0][1] = 0; mat[0][2] = 0; mat[0][3] = (double)x_count * voxel_size * 0.5;
	mat[1][0] = 0; mat[1][1] = (double)y_count * voxel_size; mat[1][2] = 0; mat[1][3] = (double)y_count * voxel_size * 0.5;
	mat[2][0] = 0; mat[2][1] = 0; mat[2][2] = (double)z_count * voxel_size; mat[2][3] = (double)z_count * voxel_size * 0.5;
	mat[3][0] = 0; mat[3][1] = 0; mat[3][2] = 0; mat[3][3] = 1;
	t_inv = mat.inverse();
	mat4 tstar = mat;
	tstar[0][3] = 0.0; tstar[1][3] = 0.0; tstar[2][3] = 0.0;
	tstar_inv = tstar.inverse();
}

VoxelGrid::~VoxelGrid()
{
	for (auto voxel : voxel_grid) {
		delete voxel;
	}
	voxel_grid.clear();
}

void VoxelGrid::set_voxel_color(int x, int y, int z, vec3 rgb)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return;
	}

	int index = get_voxel_index(x, y, z);
	voxel_grid[index]->color = rgb;
}

void VoxelGrid::set_voxel_color(vec3 xyz, vec3 rgb)
{
	vec3 ijk = world2voxel(xyz);
	return set_voxel_color(ijk[0], ijk[1], ijk[2], rgb);
}

void VoxelGrid::set_voxel_density(int x, int y, int z, double d)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return;
	}

	int index = get_voxel_index(x, y, z);
	voxel_grid[index]->density = d;
}

void VoxelGrid::set_voxel_density(vec3 xyz, double d)
{
	vec3 ijk = world2voxel(xyz);
	return set_voxel_density(ijk[0], ijk[1], ijk[2], d);
}

void VoxelGrid::set_voxel_transmissivity(int x, int y, int z, int index, double q)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return;
	}
	if (index < 0 || index >= transmissivity_count) {
		return;
	}

	int voxel_idx = get_voxel_index(x, y, z);
	voxel_grid[voxel_idx]->transmissivity[index] = q;
}

void VoxelGrid::set_voxel_transmissivity(vec3 xyz, int index, double q)
{
	vec3 ijk = world2voxel(xyz);
	return set_voxel_transmissivity(ijk[0], ijk[1], ijk[2], index, q);
}

vec3 VoxelGrid::get_voxel_color(int x, int y, int z)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return vec3(0, 0, 0);
	}

	int index = get_voxel_index(x, y, z);
	return voxel_grid[index]->color;
}

vec3 VoxelGrid::get_voxel_color(vec3 xyz)
{
	vec3 ijk = world2voxel(xyz);
	return get_voxel_color(ijk[0], ijk[1], ijk[2]);
}

double VoxelGrid::get_voxel_density(int x, int y, int z)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return default_density;
	}

	int index = get_voxel_index(x, y, z);
	return voxel_grid[index]->density;
}

double VoxelGrid::get_voxel_density(vec3 xyz)
{
	vec3 ijk = world2voxel(xyz);
	return get_voxel_density(ijk[0], ijk[1], ijk[2]);
}

double VoxelGrid::get_voxel_transmissivity(int x, int y, int z, int index)
{
	if ((x >= x_count) || (y >= y_count) || (z >= z_count) || (x < 0) || (y < 0) || (z < 0)) {
		return default_transmissivity;
	}
	if (index < 0 || index >= transmissivity_count) {
		return default_transmissivity;
	}

	int voxel_idx = get_voxel_index(x, y, z);
	return voxel_grid[voxel_idx]->transmissivity[index];
}

double VoxelGrid::get_voxel_transmissivity(vec3 xyz, int index)
{
	vec3 ijk = world2voxel(xyz);
	return get_voxel_transmissivity(ijk[0], ijk[1], ijk[2], index);
}

vec3 VoxelGrid::interp_voxel_color(double x, double y, double z)
{
	vec3 interp_color(0, 0, 0);
	double size_ratio = 1 / voxel_size;

	int x_index = floor(x * size_ratio);
	int y_index = floor(y * size_ratio);
	int z_index = floor(z * size_ratio);

	if ((x_index >= x_count) || (y_index >= y_count) || (z_index >= z_count) || (x_index < 0) || (y_index < 0) || (z_index < 0)) {
		return vec3(0, 0, 0);
	}

	for (double kk = z_index; kk <= z_index + 1; kk++) {
		for (double jj = y_index; jj <= y_index + 1; jj++) {
			for (double ii = x_index; ii <= x_index + 1; ii++) {
				double wx = (voxel_size - fabs(x - ii * voxel_size)) * size_ratio;
				double wy = (voxel_size - fabs(y - jj * voxel_size)) * size_ratio;
				double wz = (voxel_size - fabs(z - kk * voxel_size)) * size_ratio;

				double weight = wx * wy * wz;
				interp_color += weight * get_voxel_color(ii, jj, kk);
			}
		}
	}

	return interp_color;
}

vec3 VoxelGrid::interp_voxel_color(vec3 xyz)
{
	return interp_voxel_color(xyz[0], xyz[1], xyz[2]);
}

double VoxelGrid::interp_voxel_density(double x, double y, double z)
{
	double size_ratio = 1 / voxel_size;

	int x_index = floor(x * size_ratio);
	int y_index = floor(y * size_ratio);
	int z_index = floor(z * size_ratio);

	if ((x_index >= x_count) || (y_index >= y_count) || (z_index >= z_count) || (x_index < 0) || (y_index < 0) || (z_index < 0)) {
		return default_density;
	}

	double weights[8];
	double densities[8];
	int idx = 0;

	for (int kk = 0; kk <= 1; kk++) {
		double wz = (voxel_size - fabs(z - (z_index + kk) * voxel_size)) * size_ratio;
		for (int jj = 0; jj <= 1; jj++) {
			double wy = (voxel_size - fabs(y - (y_index + jj) * voxel_size)) * size_ratio;
			for (int ii = 0; ii <= 1; ii++) {
				double wx = (voxel_size - fabs(x - (x_index + ii) * voxel_size)) * size_ratio;
				weights[idx] = wx * wy * wz;
				densities[idx] = get_voxel_density(x_index + ii, y_index + jj, z_index + kk);
				idx++;
			}
		}
	}

	double interp_density = 0;
	for (int i = 0; i < 8; i++) {
		interp_density += weights[i] * densities[i];
	}

	return interp_density;
}

double VoxelGrid::interp_voxel_density(vec3 xyz)
{
	return interp_voxel_density(xyz[0], xyz[1], xyz[2]);
}

double VoxelGrid::interp_voxel_transmissivity(double x, double y, double z, int index)
{
	if (index < 0 || index >= transmissivity_count) {
		return default_transmissivity;
	}

	double interp_transmissivity = 0;
	double size_ratio = 1 / voxel_size;

	int x_index = floor(x * size_ratio);
	int y_index = floor(y * size_ratio);
	int z_index = floor(z * size_ratio);

	if ((x_index >= x_count) || (y_index >= y_count) || (z_index >= z_count) || (x_index < 0) || (y_index < 0) || (z_index < 0)) {
		return default_transmissivity;
	}

	for (double kk = z_index; kk <= z_index + 1; kk++) {
		for (double jj = y_index; jj <= y_index + 1; jj++) {
			for (double ii = x_index; ii <= x_index + 1; ii++) {
				double wx = (voxel_size - fabs(x - ii * voxel_size)) * size_ratio;
				double wy = (voxel_size - fabs(y - jj * voxel_size)) * size_ratio;
				double wz = (voxel_size - fabs(z - kk * voxel_size)) * size_ratio;

				double weight = wx * wy * wz;
				interp_transmissivity += weight * get_voxel_transmissivity(ii, jj, kk, index);
			}
		}
	}

	return interp_transmissivity;
}

double VoxelGrid::interp_voxel_transmissivity(vec3 xyz, int index)
{
	return interp_voxel_transmissivity(xyz[0], xyz[1], xyz[2], index);
}

int VoxelGrid::get_voxel_index(int x, int y, int z)
{
	return x + y * x_count + z * x_count * y_count;
}

vector<Voxel*> VoxelGrid::get_voxel_grid() { return voxel_grid; }
double VoxelGrid::get_voxel_size() { return voxel_size; }
double VoxelGrid::get_default_density() { return default_density; }
int VoxelGrid::get_transmissivity_count() { return transmissivity_count; }
int VoxelGrid::get_max_x() { return x_count; }
int VoxelGrid::get_max_y() { return y_count; }
int VoxelGrid::get_max_z() { return z_count; }
mat4 VoxelGrid::get_t_inv() { return t_inv; }
mat4 VoxelGrid::get_tstar_inv() { return tstar_inv; }

bool VoxelGrid::is_inside_grid(vec3 xyz)
{
	double x_max = x_count * voxel_size;
	double y_max = y_count * voxel_size;
	double z_max = z_count * voxel_size;

	if (xyz[0] < x_max && xyz[1] < y_max && xyz[2] < z_max && xyz[0] >= 0 && xyz[1] >= 0 && xyz[2] >= 0) {
		return true;
	}

	return false;
}

vec3 VoxelGrid::world2voxel(vec3 world)
{
	vec3 grid_root(0.0, 0.0, 0.0);
	vec3 ijk = (world - grid_root) / voxel_size;
	ijk = floor(ijk);
	return ijk;
}

vec3 VoxelGrid::voxel2world(vec3 ijk)
{
	vec3 grid_root(0.0, 0.0, 0.0);
	vec3 world = ijk * voxel_size + grid_root;
	return world;
}
