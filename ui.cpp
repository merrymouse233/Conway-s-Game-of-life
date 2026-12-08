// Implementation of the dark-themed searchable pattern sidebar and recessed grid renderer
// Attribution: Generated with assistance from Gemini (AI) for SFML 3 UI rendering.

#include "ui.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace
{
    std::string to_lower(const std::string& s)
    {
        std::string out = s;
        for (char& c : out)
        {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return out;
    }
}

PatternSidebar::PatternSidebar(float window_width, float window_height, float sidebar_width)
    : win_h(window_height), width(sidebar_width), x_offset(window_width - sidebar_width)
{
    // Load built-in macOS system fonts (SFML 3 uses openFromFile)
    const std::vector<std::string> font_paths = {
        "/System/Library/Fonts/Supplemental/Arial.ttf",
        "/System/Library/Fonts/Helvetica.ttc",
        "/System/Library/Fonts/Menlo.ttc",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const auto& path : font_paths)
    {
        if (font.openFromFile(path))
        {
            font_loaded = true;
            break;
        }
    }

    if (!font_loaded)
    {
        std::cerr << "Warning: Could not load a system font for UI text.\n";
    }

    refresh_patterns();
}

void PatternSidebar::refresh_patterns(const std::string& directory)
{
    all_patterns.clear();

    if (fs::exists(directory) && fs::is_directory(directory))
    {
        for (const auto& entry : fs::directory_iterator(directory))
        {
            std::string filename = entry.path().filename().string();
            if (filename.empty() || filename[0] == '.')
            {
                continue; // 跳过 macOS 在 U 盘生成的 ._ 隐藏文件
            }

            if (entry.is_regular_file() && entry.path().extension() == ".rle")
            {
                all_patterns.push_back({
                    entry.path().stem().string(),
                    entry.path().string()
                });
            }
        }
    }

    std::sort(all_patterns.begin(), all_patterns.end(),
              [](const PatternItem& a, const PatternItem& b) { return a.name < b.name; });

    apply_filter();
}

void PatternSidebar::apply_filter()
{
    filtered_patterns.clear();
    std::string q = to_lower(search_query);

    for (const auto& item : all_patterns)
    {
        if (q.empty() || to_lower(item.name).find(q) != std::string::npos)
        {
            filtered_patterns.push_back(item);
        }
    }

    scroll_offset = 0;
}

sf::FloatRect PatternSidebar::get_search_box_bounds() const
{
    return sf::FloatRect({x_offset + 16.f, 48.f}, {width - 32.f, 34.f});
}

sf::FloatRect PatternSidebar::get_item_bounds(int visible_index) const
{
    float start_y = 98.f;
    float item_h = 34.f;
    float gap = 6.f;
    return sf::FloatRect({x_offset + 16.f, start_y + visible_index * (item_h + gap)}, {width - 32.f, item_h});
}

std::string PatternSidebar::handle_event(const sf::Event& event, const sf::RenderWindow& window)
{
    const int max_visible = static_cast<int>((win_h - 190.f) / 40.f);

    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>())
    {
        if (mouse->button == sf::Mouse::Button::Left)
        {
            // Map raw window pixels to UI view coordinates (stays accurate even if window is resized)
            sf::Vector2f mpos = window.mapPixelToCoords(mouse->position, window.getDefaultView());

            if (get_search_box_bounds().contains(mpos))
            {
                search_focused = true;
                caret_clock.restart();
                return "";
            }
            else
            {
                search_focused = false;
            }
            // ... keep the pattern list click check below unchanged

            // Check if a pattern item in the list was clicked
            for (int i = 0; i < max_visible && (scroll_offset + i) < static_cast<int>(filtered_patterns.size()); i++)
            {
                if (get_item_bounds(i).contains(mpos))
                {
                    const auto& chosen = filtered_patterns[scroll_offset + i];
                    status_text = "Spawned: " + chosen.name;
                    return chosen.filepath;
                }
            }
        }
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        sf::Vector2i mpos = sf::Mouse::getPosition(window);
        if (mpos.x >= static_cast<int>(x_offset))
        {
            int max_scroll = std::max(0, static_cast<int>(filtered_patterns.size()) - max_visible);
            if (wheel->delta > 0)
            {
                scroll_offset = std::max(0, scroll_offset - 1);
            }
            else if (wheel->delta < 0)
            {
                scroll_offset = std::min(max_scroll, scroll_offset + 1);
            }
        }
    }
    else if (const auto* text_ev = event.getIf<sf::Event::TextEntered>())
    {
        if (search_focused)
        {
            char32_t code = text_ev->unicode;
            if (code == 8 || code == 127) // Backspace / Delete
            {
                if (!search_query.empty())
                {
                    search_query.pop_back();
                    apply_filter();
                    caret_clock.restart();
                }
            }
            else if (code >= 32 && code < 127) // Printable ASCII
            {
                search_query.push_back(static_cast<char>(code));
                apply_filter();
                caret_clock.restart();
            }
        }
    }
    else if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (search_focused && (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::Enter))
        {
            search_focused = false;
        }
    }

    return "";
}

void PatternSidebar::draw(sf::RenderWindow& window) const
{
    // 1. Sleek vertical dark gradient background (Midnight Slate -> Obsidian)
    const sf::Color top_bg(22, 27, 38);
    const sf::Color bot_bg(11, 14, 20);
    sf::VertexArray bg_grad(sf::PrimitiveType::Triangles, 6);
    bg_grad[0] = sf::Vertex{{x_offset, 0.f}, top_bg};
    bg_grad[1] = sf::Vertex{{x_offset + width, 0.f}, top_bg};
    bg_grad[2] = sf::Vertex{{x_offset + width, win_h}, bot_bg};
    bg_grad[3] = sf::Vertex{{x_offset, 0.f}, top_bg};
    bg_grad[4] = sf::Vertex{{x_offset + width, win_h}, bot_bg};
    bg_grad[5] = sf::Vertex{{x_offset, win_h}, bot_bg};
    window.draw(bg_grad);

    // Subtle top cyan accent bar & left structural border
    sf::RectangleShape top_accent({width, 3.f});
    top_accent.setPosition({x_offset, 0.f});
    top_accent.setFillColor(sf::Color(56, 189, 248));
    window.draw(top_accent);

    sf::RectangleShape left_border({2.f, win_h});
    left_border.setPosition({x_offset, 0.f});
    left_border.setFillColor(sf::Color(38, 46, 62));
    window.draw(left_border);

    // Map current mouse position for accurate hover detection
    sf::Vector2f mpos = window.mapPixelToCoords(sf::Mouse::getPosition(window), window.getDefaultView());

    // 2. Dark recessed search box with hover & cyan focus glow
    sf::FloatRect sb = get_search_box_bounds();
    bool search_hovered = sb.contains(mpos);

    sf::RectangleShape search_rect(sb.size);
    search_rect.setPosition(sb.position);
    search_rect.setFillColor(search_focused ? sf::Color(16, 23, 36) : sf::Color(10, 13, 19));
    search_rect.setOutlineThickness(search_focused ? 1.5f : 1.f);
    search_rect.setOutlineColor(search_focused ? sf::Color(56, 189, 248)
                                               : (search_hovered ? sf::Color(90, 110, 140) : sf::Color(48, 57, 74)));
    window.draw(search_rect);
    
    

    if (!font_loaded)
    {
        return;
    }

    // Header title + match count badge
    sf::Text title(font, "PATTERN LIBRARY", 12);
    title.setStyle(sf::Text::Bold);
    title.setFillColor(sf::Color(226, 232, 240));
    title.setPosition({x_offset + 18.f, 18.f});
    window.draw(title);

    sf::Text count_txt(font, std::to_string(filtered_patterns.size()), 12);
    count_txt.setFillColor(sf::Color(56, 189, 248));
    count_txt.setPosition({x_offset + width - 34.f, 18.f});
    window.draw(count_txt);

    // Search text or placeholder
    bool show_placeholder = search_query.empty() && !search_focused;
    sf::Text search_txt(font, show_placeholder ? "Search .rle patterns..." : search_query, 13);
    search_txt.setFillColor(show_placeholder ? sf::Color(100, 112, 132) : sf::Color(240, 245, 252));
    search_txt.setPosition({sb.position.x + 10.f, sb.position.y + 8.f});
    window.draw(search_txt);

    // Smooth blinking vertical bar caret when focused
    if (search_focused)
    {
        float elapsed = caret_clock.getElapsedTime().asSeconds();
        bool caret_visible = (static_cast<int>(elapsed * 2.0f) % 2) == 0;
        if (caret_visible)
        {
            sf::Vector2f caret_pos = search_txt.findCharacterPos(search_query.size());
            sf::RectangleShape caret({1.5f, 17.f});
            caret.setPosition({caret_pos.x + 1.f, sb.position.y + 8.f});
            caret.setFillColor(sf::Color(56, 189, 248));
            window.draw(caret);
        }
    }

    // 3. Pattern cards list
    const int max_visible = static_cast<int>((win_h - 190.f) / 40.f);

    if (filtered_patterns.empty())
    {
        sf::Text empty_txt(font, "No matching .rle files", 13);
        empty_txt.setFillColor(sf::Color(100, 112, 132));
        empty_txt.setPosition({x_offset + 20.f, 108.f});
        window.draw(empty_txt);
    }

    for (int i = 0; i < max_visible && (scroll_offset + i) < static_cast<int>(filtered_patterns.size()); i++)
    {
        sf::FloatRect ib = get_item_bounds(i);
        bool hovered = ib.contains(mpos);

        sf::RectangleShape card(ib.size);
        card.setPosition(ib.position);
        card.setFillColor(hovered ? sf::Color(32, 41, 56) : sf::Color(22, 28, 39));
        card.setOutlineThickness(1.f);
        card.setOutlineColor(hovered ? sf::Color(56, 189, 248, 180) : sf::Color(38, 46, 62));
        window.draw(card);

        // Glowing left indicator bar on hover
        if (hovered)
        {
            sf::RectangleShape indicator({3.f, ib.size.y - 8.f});
            indicator.setPosition({ib.position.x + 1.f, ib.position.y + 4.f});
            indicator.setFillColor(sf::Color(56, 189, 248));
            window.draw(indicator);
        }

        sf::Text label(font, filtered_patterns[scroll_offset + i].name, 13);
        label.setFillColor(hovered ? sf::Color(248, 250, 252) : sf::Color(203, 213, 225));
        label.setPosition({ib.position.x + 14.f, ib.position.y + 8.f});
        window.draw(label);
    }

    // 4. Footer status & formatted shortcut hints
    float footer_y = win_h - 80.f;
    sf::RectangleShape footer_line({width - 32.f, 1.f});
    footer_line.setPosition({x_offset + 16.f, footer_y});
    footer_line.setFillColor(sf::Color(38, 46, 62));
    window.draw(footer_line);

    sf::Text status_lbl(font, status_text, 11);
    status_lbl.setFillColor(sf::Color(52, 211, 153)); // Emerald green status readout
    status_lbl.setPosition({x_offset + 16.f, footer_y + 10.f});
    window.draw(status_lbl);

    sf::Text hints_lbl(font, "[Space] Pause   [->] Step\n[+/-] Speed     [C] Clear", 11);
    hints_lbl.setFillColor(sf::Color(135, 148, 170));
    hints_lbl.setPosition({x_offset + 16.f, footer_y + 32.f});
    window.draw(hints_lbl);
}

void build_inset_grid(sf::VertexArray& quads, sf::VertexArray& bevel_lines,
                      int view_min_x, int view_max_x, int view_min_y, int view_max_y,
                      float view_width)
{
    quads.clear();
    bevel_lines.clear();

    // Recessed tile bevels when zoomed in closely
    if (view_width < 180.f)
    {
        const sf::Color tile_recess(223, 228, 236);   // Slightly darker inner cell floor
        const sf::Color inner_shadow(186, 194, 206);  // Top & left recessed shadow
        const sf::Color inner_light(250, 252, 255);   // Bottom & right highlight lip
        const float pad = 0.08f;

        for (int y = view_min_y; y <= view_max_y; y++)
        {
            for (int x = view_min_x; x <= view_max_x; x++)
            {
                float x0 = static_cast<float>(x) + pad;
                float y0 = static_cast<float>(y) + pad;
                float x1 = static_cast<float>(x + 1) - pad;
                float y1 = static_cast<float>(y + 1) - pad;

                // Recessed inner quad
                quads.append(sf::Vertex{{x0, y0}, tile_recess});
                quads.append(sf::Vertex{{x1, y0}, tile_recess});
                quads.append(sf::Vertex{{x1, y1}, tile_recess});

                quads.append(sf::Vertex{{x0, y0}, tile_recess});
                quads.append(sf::Vertex{{x1, y1}, tile_recess});
                quads.append(sf::Vertex{{x0, y1}, tile_recess});

                // Top & left shadow bevel
                bevel_lines.append(sf::Vertex{{x0, y0}, inner_shadow});
                bevel_lines.append(sf::Vertex{{x1, y0}, inner_shadow});
                bevel_lines.append(sf::Vertex{{x0, y0}, inner_shadow});
                bevel_lines.append(sf::Vertex{{x0, y1}, inner_shadow});

                // Bottom & right highlight bevel
                bevel_lines.append(sf::Vertex{{x0, y1}, inner_light});
                bevel_lines.append(sf::Vertex{{x1, y1}, inner_light});
                bevel_lines.append(sf::Vertex{{x1, y0}, inner_light});
                bevel_lines.append(sf::Vertex{{x1, y1}, inner_light});
            }
        }
    }
    // Lightweight subtle lines at medium zoom levels
    else if (view_width < 340.f)
    {
        const sf::Color line_color(208, 214, 224);
        for (int x = view_min_x; x <= view_max_x + 1; x++)
        {
            float fx = static_cast<float>(x);
            bevel_lines.append(sf::Vertex{{fx, static_cast<float>(view_min_y)}, line_color});
            bevel_lines.append(sf::Vertex{{fx, static_cast<float>(view_max_y + 1)}, line_color});
        }
        for (int y = view_min_y; y <= view_max_y + 1; y++)
        {
            float fy = static_cast<float>(y);
            bevel_lines.append(sf::Vertex{{static_cast<float>(view_min_x), fy}, line_color});
            bevel_lines.append(sf::Vertex{{static_cast<float>(view_max_x + 1), fy}, line_color});
        }
    }
}