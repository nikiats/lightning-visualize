#pragma once

#include "math3d.h"
#include "voxelgrid.h"
#include "lightning.h"

double ray_cube_slabs_intersection(vec3 const& ro, vec3 const& rd, mat4 const& t_inv, mat4 const& tstar_inv);

void march_ray(vec3 orig, vec3 dir, VoxelGrid* grid, double step, vector<vec3>& points)
{
	double t = ray_cube_slabs_intersection(orig, dir, grid->get_t_inv(), grid->get_tstar_inv());

	if (t < EPSILON) {
		points.push_back(vec3(-1, -1, -1));
		return;
	}

	if (!grid->is_inside_grid(orig)) {
		orig = orig + (t + EPSILON) * dir;
	}

	while (grid->is_inside_grid(orig)) {
		points.push_back(orig);
		orig = orig + step * dir;
	}
}

void march_ray_voxel(vec3 orig, vec3 dir, VoxelGrid* grid, vector<vec3>& points)
{
	double t = ray_cube_slabs_intersection(orig, dir, grid->get_t_inv(), grid->get_tstar_inv());

	if (t < EPSILON) {
		points.push_back(vec3(-1, -1, -1));
		return;
	}

	vec3 start, end;

	if (!grid->is_inside_grid(orig)) {
		start = orig + (t + EPSILON) * dir;
		end = orig + (ray_cube_slabs_intersection(start, dir, grid->get_t_inv(), grid->get_tstar_inv()) + EPSILON) * dir;
	}
	else {
		start = orig;
		end = orig + (t + EPSILON) * dir;
	}

	vec3 point = start;
	double voxel_size = grid->get_voxel_size();

	double dir_x, dir_y, dir_z;
	if (dir[0] != 0) dir_x = 1 / dir[0];
	if (dir[1] != 0) dir_y = 1 / dir[1];
	if (dir[2] != 0) dir_z = 1 / dir[2];

	vec3 voxel = grid->world2voxel(point);
	vec3 voxel0 = grid->voxel2world(voxel);
	vec3 voxel1 = grid->voxel2world(voxel + vec3(1, 1, 1));

	double t_max_x = 1000000;	double t_max_y = 1000000;	double t_max_z = 1000000;
	if (dir[0] < 0.0) t_max_x = (voxel0[0] - point[0]) * dir_x;
	if (dir[0] > 0.0) t_max_x = (voxel1[0] - point[0]) * dir_x;
	if (dir[1] < 0.0) t_max_y = (voxel0[1] - point[1]) * dir_y;
	if (dir[1] > 0.0) t_max_y = (voxel1[1] - point[1]) * dir_y;
	if (dir[2] < 0.0) t_max_z = (voxel0[2] - point[2]) * dir_z;
	if (dir[2] > 0.0) t_max_z = (voxel1[2] - point[2]) * dir_z;

	double step_x = (dir[0] < 0.0) ? -voxel_size : voxel_size;
	double step_y = (dir[1] < 0.0) ? -voxel_size : voxel_size;
	double step_z = (dir[2] < 0.0) ? -voxel_size : voxel_size;

	double t_delta_x = voxel_size * fabs(dir_x);
	double t_delta_y = voxel_size * fabs(dir_y);
	double t_delta_z = voxel_size * fabs(dir_z);

	do {
		points.push_back(point);

		if (t_max_x < t_max_y) {
			if (t_max_x < t_max_z) {
				point[0] = point[0] + step_x;
				t_max_x = t_max_x + t_delta_x;
			}
			else {
				point[2] = point[2] + step_z;
				t_max_z = t_max_z + t_delta_z;
			}
		}
		else {
			if (t_max_y < t_max_z) {
				point[1] = point[1] + step_y;
				t_max_y = t_max_y + t_delta_y;
			}
			else {
				point[2] = point[2] + step_z;
				t_max_z = t_max_z + t_delta_z;
			}
		}
	} while ((grid->is_inside_grid(point)));
}

void march_ray_voxel_bresenham(vec3 orig, vec3 dir, VoxelGrid* grid, vector<vec3>& points)
{
	double t = ray_cube_slabs_intersection(orig, dir, grid->get_t_inv(), grid->get_tstar_inv());

	if (t < EPSILON) {
		points.push_back(vec3(-1, -1, -1));
		return;
	}

	vec3 start, end;

	if (!grid->is_inside_grid(orig)) {
		start = orig + (t + EPSILON) * dir;
		end = orig + (ray_cube_slabs_intersection(start, dir, grid->get_t_inv(), grid->get_tstar_inv()) + EPSILON) * dir;
	}
	else {
		start = orig;
		end = orig + (t + EPSILON) * dir;
	}

	vec3 point = start;
	double err_1, err_2;

	double dx = end[0] - start[0];
	double dy = end[1] - start[1];
	double dz = end[2] - start[2];

	double inc = grid->get_voxel_size();
	double x_inc = (dx < 0) ? -inc : inc;
	double y_inc = (dy < 0) ? -inc : inc;
	double z_inc = (dz < 0) ? -inc : inc;

	double x_length = fabs(dx);
	double y_length = fabs(dy);
	double z_length = fabs(dz);

	double dx2 = dx * 2;
	double dy2 = dy * 2;
	double dz2 = dz * 2;

	if ((x_length >= y_length) && (x_length >= z_length)) {
		err_1 = dy2 - x_length;
		err_2 = dz2 - x_length;
		for (double ii = 0; ii < x_length; ii += inc) {
			points.push_back(point);
			if (err_1 > 0) {
				point[1] += y_inc;
				err_1 -= dx2;
			}
			if (err_2 > 0) {
				point[2] += z_inc;
				err_2 -= dx2;
			}
			err_1 += dy2;
			err_2 += dz2;
			point[0] += x_inc;
		}
	}
	else if ((y_length >= x_length) && (y_length >= z_length)) {
		err_1 = dx2 - y_length;
		err_2 = dz2 - y_length;
		for (double ii = 0; ii < y_length; ii += inc) {
			points.push_back(point);
			if (err_1 > 0) {
				point[0] += x_inc;
				err_1 -= dy2;
			}
			if (err_2 > 0) {
				point[2] += z_inc;
				err_2 -= dy2;
			}
			err_1 += dx2;
			err_2 += dz2;
			point[1] += y_inc;
		}
	}
	else {
		err_1 = dy2 - z_length;
		err_2 = dx2 - z_length;
		for (double ii = 0; ii < z_length; ii += inc) {
			points.push_back(point);
			if (err_1 > 0) {
				point[1] += y_inc;
				err_1 -= dz2;
			}
			if (err_2 > 0) {
				point[0] += x_inc;
				err_2 -= dz2;
			}
			err_1 += dy2;
			err_2 += dx2;
			point[2] += z_inc;
		}
	}
	points.push_back(point);
}

double ray_cube_slabs_intersection(vec3 const& ro, vec3 const& rd, mat4 const& t_inv, mat4 const& tstar_inv)
{
	vec3 o = t_inv * ro;
	vec3 d = tstar_inv * rd;
	vec3 dn = d.normalized();

	double t = -1.0;
	double t_min = -100000;
	double t_max = 100000;
	int nside;

	vec3 ac = vec3(0, 0, 0);
	vec3 p = ac - o;

	for (int ii = 0; ii < 3; ii++) {
		double e = p[ii];
		double f = dn[ii];
		if (fabs(f) > EPSILON) {
			double fdiv = 1 / f;
			double t1 = (e + 0.5) * fdiv;
			double t2 = (e - 0.5) * fdiv;
			if (t1 > t2) swap(t1, t2);
			if (t1 > t_min) { t_min = t1; nside = (ii + 1); }
			if (t2 < t_max) { t_max = t2; }
			if (t_min > t_max || t_max < 0) return t;
		}
		else if (-e - 0.5 > 0 || -e + 0.5 < 0) return t;
	}

	if (t_min > EPSILON) { t = t_min / d.length(); nside *= 1; }
	else { t = t_max / d.length(); nside *= -1; }

	vec3 n3o(0, 0, 0);
	switch (nside) {
	case  1: n3o = vec3(1, 0, 0); break;
	case -1: n3o = vec3(-1, 0, 0); break;
	case  2: n3o = vec3(0, 1, 0); break;
	case -2: n3o = vec3(0, -1, 0); break;
	case  3: n3o = vec3(0, 0, 1); break;
	case -3: n3o = vec3(0, 0, -1); break;
	default: break;
	}

	return t;
}
