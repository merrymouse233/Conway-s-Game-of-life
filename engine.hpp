#pragma once
#include <iostream>
#include <vector>
#include <algorithm>
#include <array>

using ll = long long;
bool get_cell(const std::vector<ll>& grid, int x, int y);
void set_cell(std::vector<ll> &grid, int x, int y, bool alive);
int count_neighbors(const std::vector<ll> &grid, int x, int y);
void update_grid(std::vector<ll> &grid, std::vector<ll> &new_grid, int &min_x, int &max_x, int &min_y, int &max_y);