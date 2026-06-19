#pragma once

#include <vector>
#include <fstream>
#include <sstream>

#include "math3d.h"

struct Voxel {
	vec3 color;
	double density;
	std::vector<double> transmissivity;
};

class VoxelGrid {
public:
	VoxelGrid();
	VoxelGrid(double size, int x, int y, int z, double d, int transmissivity_count = 2, double default_transmissivity = 0.0);
	VoxelGrid(string filename, int transmissivity_count, double default_transmissivity = 0.0);
	~VoxelGrid();

	void set_voxel_color(int x, int y, int z, vec3 rgb);
	void set_voxel_color(vec3 xyz, vec3 rgb);
	void set_voxel_density(int x, int y, int z, double q);
	void set_voxel_density(vec3 xyz, double q);
	void set_voxel_transmissivity(int x, int y, int z, int index, double q);
	void set_voxel_transmissivity(vec3 xyz, int index, double q);

	vec3 get_voxel_color(int x, int y, int z);
	vec3 get_voxel_color(vec3 xyz);
	double get_voxel_density(int x, int y, int z);
	double get_voxel_density(vec3 xyz);
	double get_voxel_transmissivity(int x, int y, int z, int index);
	double get_voxel_transmissivity(vec3 xyz, int index);

	vec3 interp_voxel_color(double x, double y, double z);
	vec3 interp_voxel_color(vec3 xyz);
	double interp_voxel_density(double x, double y, double z);
	double interp_voxel_density(vec3 xyz);
	double interp_voxel_transmissivity(double x, double y, double z, int index);
	double interp_voxel_transmissivity(vec3 xyz, int index);

	int get_voxel_index(int x, int y, int z);
	vector<Voxel*> get_voxel_grid();
	double get_voxel_size();
	double get_default_density();
	int get_transmissivity_count();
	int get_max_x(); int get_max_y(); int get_max_z();
	mat4 get_t_inv(); mat4 get_tstar_inv();

	bool is_inside_grid(vec3 xyz);
	vec3 world2voxel(vec3 world);
	vec3 voxel2world(vec3 voxel);

private:
	double voxel_size;
	int x_count, y_count, z_count;
	double default_density;
	int transmissivity_count;
	double default_transmissivity;
	vector<Voxel*> voxel_grid;

	mat4 t_inv;
	mat4 tstar_inv;

	friend class VolumeRender;
};
