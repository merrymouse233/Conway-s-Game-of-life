#include "parser.hpp"
#include "engine.hpp"
#include <string>
#include <vector>
#include <fstream>


using namespace std;


bool load_rle(const string& filepath, vector<ll>& grid, int start_x, int start_y,int& min_x, int& max_x, int& min_y, int& max_y)
{
    // 1. Open the file
    ifstream file(filepath);
    if(!file.is_open())
    {
        return false; // Failed to open file
    }

    // 2. Read line by line
    string line;
    int cur_x = start_x;
    int cur_y = start_y;
    int count = 0; // Stores the repeat number before a command
    while(getline(file, line))
    {
        // Skip empty lines, comments ('#'), and the header line ('x')
        if (line.empty() || line[0] == '#' || line[0] == 'x')
        {
            continue;
        }
        if (line.find('x') != string::npos && line.find('y') != string::npos)
        {
            vector<int> nums;
            int num = 0;
            bool in_num = false;

            for (char c : line)
            {
                if (c >= '0' && c <= '9')
                {
                    num = num * 10 + (c - '0');
                    in_num = true;
                }
                else if (in_num)
                {
                    nums.push_back(num);
                    num = 0;
                    in_num = false;
                }
            }
            if (cur_x >= 0 && cur_x < 10000 && cur_y >= 0 && cur_y < 10000)
            {
                set_cell(grid, cur_x, cur_y, true);
                min_x = min(min_x, cur_x), max_x = max(max_x, cur_x), min_y = min(min_y, cur_y), max_y = max(max_y, cur_y);
            }

            if (nums.size() >= 2)
            {
                start_x -= nums[0] / 2;
                start_y -= nums[1] / 2;
                cur_x = start_x;
                cur_y = start_y;
            }
            continue;
        }

        // --- Step 2 goes here: process every character in 'line' ---
        for(char c: line)
        {
            if(c >= '0' && c <= '9')
            {
                count = count * 10 + (c - '0');
            }
            else if(c == 'b')
            {
                int n = (count == 0) ? 1 : count;
                cur_x += n;
                count = 0;
            }
            else if(c == 'o')
            {
                int n = (count == 0) ? 1 : count;
                for(int i = 0;i < n;i++)
                {
                    if (cur_x >= 0 && cur_x < 10000 && cur_y >= 0 && cur_y < 10000)
                    {
                        set_cell(grid, cur_x, cur_y, true);
                    }
                    min_x = min(min_x, cur_x), max_x = max(max_x, cur_x), min_y = min(min_y, cur_y), max_y = max(max_y, cur_y);
                    cur_x++;
                }
                count = 0;
            }
            else if(c == '$')
            {
                int n = (count == 0) ? 1 : count;
                count = 0;
                cur_y += n;
                cur_x = start_x;
            }
            else if(c == '!')
            {
                return true;
            }
        }
    }
    return true;
}