// UI sidebar (searchable RLE pattern browser) and inset grid renderer
// Attribution: SFML 3 HUD layout, blinking caret text input, and recessed grid geometry
// were generated with assistance from Gemini (AI).

#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

struct PatternItem
{
    std::string name;
    std::string filepath;
};

class PatternSidebar
{
public:
    PatternSidebar(float window_width, float window_height, float sidebar_width = 260.f);

    // Scan the patterns/ directory for all .rle files
    void refresh_patterns(const std::string& directory = "patterns");

    // Handle mouse clicks, wheel scrolling, and search text input; returns selected filepath if clicked
    std::string handle_event(const sf::Event& event, const sf::RenderWindow& window);

    // Draw the dark gradient sidebar, search box with blinking caret, and pattern list
    void draw(sf::RenderWindow& window) const;

    bool is_search_focused() const { return search_focused; }
    float get_width() const { return width; }
    void set_status(const std::string& msg) { status_text = msg; }

private:
    float win_h;
    float width;
    float x_offset;

    sf::Font font;
    bool font_loaded = false;

    std::vector<PatternItem> all_patterns;
    std::vector<PatternItem> filtered_patterns;
    std::string search_query;
    std::string status_text = "Click a pattern to spawn";
    bool search_focused = false;
    int scroll_offset = 0;
    sf::Clock caret_clock; // Controls search input cursor blinking

    void apply_filter();
    sf::FloatRect get_search_box_bounds() const;
    sf::FloatRect get_item_bounds(int visible_index) const;
};

// Build batched geometry for an inset/recessed grid look
void build_inset_grid(sf::VertexArray& quads, sf::VertexArray& bevel_lines,
                      int view_min_x, int view_max_x, int view_min_y, int view_max_y,
                      float view_width);