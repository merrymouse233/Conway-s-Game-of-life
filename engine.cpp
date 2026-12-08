// Architecture and core logic independently designed and implemented by myself;
// Gemini (AI) assisted solely with edge-case debugging and code review.
#include "engine.hpp"
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>


using namespace std;
using ll = long long;


void update_grid(vector<ll>& grid, vector<ll>& new_grid, int& min_x, int& max_x, int& min_y, int& max_y)
{
    fill(new_grid.begin(), new_grid.end(), 0);
    int next_min_x = 9999,next_max_x = 0,next_min_y = 9999 ,next_max_y = 0;
    if(min_x - 1 >= 0)
    min_x--;
    if(max_x + 1 < 10000)
    max_x++;
    if(min_y - 1>=0)
    min_y--;
    if(max_y + 1 < 10000)
    max_y++;
    for(int y = min_y;y <= max_y;y++)
    {
        for(int x = min_x;x <= max_x;x++)
        {
            int neighbors = count_neighbors(grid, x, y);
            if(neighbors > 3)
            {
                set_cell(new_grid, x, y, false);
            }
            else if(neighbors == 3)
            {
                set_cell(new_grid, x, y, true);
            }
            else if(neighbors == 2)
            {
                if(get_cell(grid, x, y))
                set_cell(new_grid, x, y, true);
            }
            else if(neighbors < 2)
            {
                set_cell(new_grid, x, y, false);
            }
            if(get_cell(new_grid, x, y))
            {
               if(x < next_min_x)
               next_min_x = x;
               if(x > next_max_x)
               next_max_x = x;
               if(y < next_min_y)
               next_min_y = y;
               if(y > next_max_y)
               next_max_y = y; 
            }
        }
    }
    min_x = next_min_x, max_x = next_max_x, min_y = next_min_y, max_y = next_max_y;
    swap(grid, new_grid);
}


bool get_cell(const vector<ll> &grid, int x,int y)
{
    int index = y * 10000 + x;
    int whichll = index >> 6;
    int position = index & 63;
    return grid[whichll] & (1ULL << position);
}


void set_cell(vector<ll> &new_grid, int x, int y, bool alive)
{
    int index = y * 10000 + x;
    int whichll = index >> 6;
    int position = index & 63;
    if(alive)
    {
        new_grid[whichll] |= (1ULL << position);
    }
    else
    {
        new_grid[whichll] &= (~(1ULL << position));
    }
}


int count_neighbors(const vector<ll>& grid, int x, int y)
{
    int sum = 0;
    for(int di = -1;di < 2;di++)
    {
        for(int dj = -1;dj < 2;dj++)
        { 
            int i = di + y,j = dj + x;
            if(i != y || j != x)
            {
                if(0 <= i && i < 10000)
                {
                    if(0 <= j && j < 10000)
                    {
                        if(get_cell(grid,j,i))
                        {
                            sum++;
                        }
                    }
                }
            }
        }
    }
    return sum;
}

