#pragma once
#include "engine.hpp"
#include <string>
#include <vector>
#include <fstream>


bool load_rle(const std::string& filepath, std::vector<ll>& grid, int start_x, int start_y,int& min_x, int& max_x, int& min_y, int& max_y);