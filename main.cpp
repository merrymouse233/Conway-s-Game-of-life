// Main entry point and SFML visualization for Conway's Game of Life (10000 x 10000)
// Attribution: SFML rendering loop, batching (VertexArray), viewport culling, UI integration,
// and cross-platform bundle path resolution were implemented with assistance from Gemini (AI).
// Core simulation engine and RLE parser are integrated from author-implemented modules.

#include "engine.hpp"
#include "parser.hpp"
#include "ui.hpp"
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <commdlg.h>
#endif

namespace fs = std::filesystem;
using namespace std;
using ll = long long;

constexpr int GRID_DIM = 10000;
constexpr size_t GRID_SIZE = (10000ULL * 10000ULL) / 64;
constexpr float WIN_W = 1280.f;
constexpr float WIN_H = 720.f;
constexpr float SIDEBAR_W = 260.f;

// Resolve the directory containing the running executable (works when double-clicked)
fs::path get_executable_dir()
{
#ifdef __APPLE__
    uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size);
    string buf(size, '\0');
    if (_NSGetExecutablePath(buf.data(), &size) == 0)
    {
        return fs::weakly_canonical(fs::path(buf.c_str())).parent_path();
    }
#elif defined(_WIN32)
    wchar_t buf[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH)
    {
        return fs::weakly_canonical(fs::path(buf)).parent_path();
    }
#endif
    return fs::current_path();
}

// Locate the patterns directory for both macOS .app bundles and standard folders
fs::path get_patterns_dir()
{
    fs::path exe_dir = get_executable_dir();
    fs::path bundle_res = exe_dir / "../Resources/patterns";
    if (fs::exists(bundle_res))
    {
        return fs::weakly_canonical(bundle_res);
    }
    return exe_dir / "patterns";
}

// Open native file dialog (Finder on macOS, Explorer on Windows) to pick an .rle file
string open_rle_dialog()
{
#ifdef __APPLE__
    const char* cmd =
        "osascript -e 'try' "
        "-e 'POSIX path of (choose file with prompt \"Select an RLE pattern\" of type {\"rle\", \"public.plain-text\"})' "
        "-e 'end try' 2>/dev/null";

    FILE* pipe = popen(cmd, "r");
    if (!pipe)
    {
        return "";
    }

    char buffer[1024];
    string result;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    {
        result += buffer;
    }
    pclose(pipe);

    while (!result.empty() && (result.back() == '\n' || result.back() == '\r'))
    {
        result.pop_back();
    }
    return result;
#elif defined(_WIN32)
    char filename[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = "RLE Pattern Files (*.rle)\0*.rle;*.txt\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    return GetOpenFileNameA(&ofn) ? string(filename) : "";
#else
    return "";
#endif
}

int main()
{
    const fs::path patterns_dir = get_patterns_dir();

    // 1. Initialize double-buffered bit-packed grids and dynamic bounding box
    vector<ll> grid(GRID_SIZE, 0);
    vector<ll> new_grid(GRID_SIZE, 0);
    int min_x = GRID_DIM - 1, max_x = 0, min_y = GRID_DIM - 1, max_y = 0;

    if (!load_rle((patterns_dir / "gun.rle").string(), grid, 5000, 5000, min_x, max_x, min_y, max_y))
    {
        cerr << "Warning: Failed to load initial pattern 'gun.rle'\n";
    }

    // 2. Create SFML window, world camera (left canvas), and right-side pattern browser
    sf::RenderWindow window(sf::VideoMode({static_cast<unsigned int>(WIN_W), static_cast<unsigned int>(WIN_H)}),
                            "Conway's Game of Life by MerryMouse");
    window.setFramerateLimit(60);

    // Restrict world viewport to the left 1020x720 canvas with a 17:12 aspect ratio (136x96 cells)
    sf::View world_view(sf::Vector2f(5000.f, 5000.f), sf::Vector2f(136.f, 96.f));
    world_view.setViewport(sf::FloatRect({0.f, 0.f}, {(WIN_W - SIDEBAR_W) / WIN_W, 1.f}));
    window.setView(world_view);
    window.requestFocus(); // Activate window immediately so the very first click registers

    PatternSidebar sidebar(WIN_W, WIN_H, SIDEBAR_W);
    sidebar.refresh_patterns(patterns_dir.string());

    // 3. Simulation & interaction state variables
    bool paused = false;
    bool step_once = false;
    bool dragging = false;
    float target_gps = 15.0f;
    sf::Clock sim_clock;
    sf::Vector2i last_mouse_pos;

    // Batch rendering buffers
    sf::VertexArray cell_vertices(sf::PrimitiveType::Triangles);
    sf::VertexArray grid_quads(sf::PrimitiveType::Triangles);
    sf::VertexArray grid_bevels(sf::PrimitiveType::Lines);
    const sf::Color cell_color(24, 28, 36); // Deep charcoal black for crisp contrast

    // 4. Main application loop
    while (window.isOpen())
    {
        // --- Event Handling ---
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }

            // Let sidebar handle UI clicks, scrolling, and search input first
            string selected_rle = sidebar.handle_event(*event, window);
            if (!selected_rle.empty())
            {
                sf::Vector2f cam_center = world_view.getCenter();
                if (!load_rle(selected_rle, grid,
                              static_cast<int>(cam_center.x), static_cast<int>(cam_center.y),
                              min_x, max_x, min_y, max_y))
                {
                    sidebar.set_status("Error loading file");
                }
            }

            // Keyboard shortcuts (disabled while typing in the search bar)
            if (!sidebar.is_search_focused())
            {
                if (const auto* key = event->getIf<sf::Event::KeyPressed>())
                {
                    if (key->code == sf::Keyboard::Key::Space)
                    {
                        paused = !paused;
                        if (!paused)
                        {
                            sim_clock.restart();
                        }
                    }
                    else if (key->code == sf::Keyboard::Key::Right && paused)
                    {
                        step_once = true;
                    }
                    else if (key->code == sf::Keyboard::Key::Equal || key->code == sf::Keyboard::Key::Add)
                    {
                        target_gps = min(60.0f, target_gps + 5.0f);
                        window.setTitle("Conway's Game of Life | Speed: " + to_string(static_cast<int>(target_gps)) + " GPS");
                    }
                    else if (key->code == sf::Keyboard::Key::Hyphen || key->code == sf::Keyboard::Key::Subtract)
                    {
                        target_gps = max(1.0f, target_gps - 5.0f);
                        window.setTitle("Conway's Game of Life | Speed: " + to_string(static_cast<int>(target_gps)) + " GPS");
                    }
                    else if (key->code == sf::Keyboard::Key::C)
                    {
                        fill(grid.begin(), grid.end(), 0);
                        min_x = GRID_DIM - 1; max_x = 0;
                        min_y = GRID_DIM - 1; max_y = 0;
                        sidebar.set_status("Grid cleared");
                    }
                    else if (key->code == sf::Keyboard::Key::R)
                    {
                        sidebar.refresh_patterns(patterns_dir.string());
                        sidebar.set_status("Pattern list refreshed");
                    }
                    else if (key->code == sf::Keyboard::Key::I)
                    {
                        string chosen_path = open_rle_dialog();
                        window.requestFocus(); // Restore focus after file dialog closes

                        if (!chosen_path.empty())
                        {
                            fs::path src_path(chosen_path);
                            sf::Vector2f cam_center = world_view.getCenter();

                            if (load_rle(src_path.string(), grid,
                                         static_cast<int>(cam_center.x), static_cast<int>(cam_center.y),
                                         min_x, max_x, min_y, max_y))
                            {
                                std::error_code ec;
                                fs::create_directories(patterns_dir, ec);
                                fs::path dest = patterns_dir / src_path.filename();
                                if (fs::copy_file(src_path, dest, fs::copy_options::skip_existing, ec))
                                {
                                    sidebar.refresh_patterns(patterns_dir.string());
                                }
                                sidebar.set_status("Imported: " + src_path.stem().string());
                            }
                            else
                            {
                                sidebar.set_status("Failed to parse .rle");
                            }
                        }
                    }
                }
            }

            // Mouse wheel zoom (only when cursor is over the left canvas)
            if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
            {
                if (wheel->position.x < static_cast<int>(WIN_W - SIDEBAR_W))
                {
                    float zoom_factor = (wheel->delta > 0) ? 0.85f : 1.15f;
                    world_view.zoom(zoom_factor);
                }
            }
            // Right-click drag to pan camera
            else if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (mouse->button == sf::Mouse::Button::Right &&
                    mouse->position.x < static_cast<int>(WIN_W - SIDEBAR_W))
                {
                    dragging = true;
                    last_mouse_pos = mouse->position;
                }
            }
            else if (const auto* mouse = event->getIf<sf::Event::MouseButtonReleased>())
            {
                if (mouse->button == sf::Mouse::Button::Right)
                {
                    dragging = false;
                }
            }
            else if (const auto* mouse = event->getIf<sf::Event::MouseMoved>())
            {
                if (dragging)
                {
                    sf::Vector2f old_world = window.mapPixelToCoords(last_mouse_pos, world_view);
                    sf::Vector2f new_world = window.mapPixelToCoords(mouse->position, world_view);
                    world_view.move(old_world - new_world);
                    last_mouse_pos = mouse->position;
                }
            }
        }

        // Left mouse button held over the left canvas: draw live cells
        if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left))
        {
            sf::Vector2i pixel_pos = sf::Mouse::getPosition(window);
            if (pixel_pos.x >= 0 && pixel_pos.x < static_cast<int>(WIN_W - SIDEBAR_W) &&
                pixel_pos.y >= 0 && pixel_pos.y < static_cast<int>(WIN_H))
            {
                sf::Vector2f world_pos = window.mapPixelToCoords(pixel_pos, world_view);
                int cx = static_cast<int>(world_pos.x);
                int cy = static_cast<int>(world_pos.y);

                if (cx >= 0 && cx < GRID_DIM && cy >= 0 && cy < GRID_DIM)
                {
                    set_cell(grid, cx, cy, true);
                    min_x = min(min_x, cx);
                    max_x = max(max_x, cx);
                    min_y = min(min_y, cy);
                    max_y = max(max_y, cy);
                }
            }
        }

        // --- Simulation Step ---
        if (min_x <= max_x && min_y <= max_y)
        {
            bool auto_step = !paused && (sim_clock.getElapsedTime().asSeconds() >= 1.0f / target_gps);
            bool manual_step = paused && step_once;

            if (auto_step || manual_step)
            {
                update_grid(grid, new_grid, min_x, max_x, min_y, max_y);
                if (auto_step)
                {
                    sim_clock.restart();
                }
                if (manual_step)
                {
                    step_once = false;
                }
            }
        }

        // --- Render World Canvas ---
        window.setView(world_view);

        sf::Vector2f center = world_view.getCenter();
        sf::Vector2f size = world_view.getSize();
        int view_min_x = max(0, static_cast<int>(center.x - size.x / 2.f) - 1);
        int view_max_x = min(GRID_DIM - 1, static_cast<int>(center.x + size.x / 2.f) + 1);
        int view_min_y = max(0, static_cast<int>(center.y - size.y / 2.f) - 1);
        int view_max_y = min(GRID_DIM - 1, static_cast<int>(center.y + size.y / 2.f) + 1);

        build_inset_grid(grid_quads, grid_bevels, view_min_x, view_max_x, view_min_y, view_max_y, size.x);

        cell_vertices.clear();
        int render_min_x = max(view_min_x, min_x);
        int render_max_x = min(view_max_x, max_x);
        int render_min_y = max(view_min_y, min_y);
        int render_max_y = min(view_max_y, max_y);

        for (int y = render_min_y; y <= render_max_y; y++)
        {
            for (int x = render_min_x; x <= render_max_x; x++)
            {
                if (get_cell(grid, x, y))
                {
                    float fx = static_cast<float>(x) + 0.06f;
                    float fy = static_cast<float>(y) + 0.06f;
                    float sz = 0.88f; // Slightly inset cell block to sit cleanly inside the tile slot

                    cell_vertices.append(sf::Vertex{{fx, fy}, cell_color});
                    cell_vertices.append(sf::Vertex{{fx + sz, fy}, cell_color});
                    cell_vertices.append(sf::Vertex{{fx + sz, fy + sz}, cell_color});

                    cell_vertices.append(sf::Vertex{{fx, fy}, cell_color});
                    cell_vertices.append(sf::Vertex{{fx + sz, fy + sz}, cell_color});
                    cell_vertices.append(sf::Vertex{{fx, fy + sz}, cell_color});
                }
            }
        }

        window.clear(sf::Color(232, 236, 242)); // Soft cool slate-white board
        window.draw(grid_quads);
        window.draw(grid_bevels);
        window.draw(cell_vertices);

        // --- Render Fixed Right Sidebar UI ---
        window.setView(window.getDefaultView());
        sidebar.draw(window);

        window.display();
    }

    return 0;
}