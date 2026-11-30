#include "retro_chess/gui.hpp"
#include "retro_chess/commands.hpp"

#include <SDL.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace retro_chess {
namespace {

struct Color {
    Uint8 r;
    Uint8 g;
    Uint8 b;
    Uint8 a = 255;
};

constexpr Color background{20, 25, 23};
constexpr Color panel{31, 39, 35};
constexpr Color line{56, 68, 59};
constexpr Color mint{176, 218, 110};
constexpr Color amber{241, 181, 90};
constexpr Color pale{232, 235, 219};
constexpr Color muted{150, 164, 148};
constexpr Color light_square{232, 235, 208};
constexpr Color dark_square{118, 150, 86};

void set_color(SDL_Renderer* renderer, Color color) {
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
}

void fill(SDL_Renderer* renderer, int x, int y, int width, int height, Color color) {
    set_color(renderer, color);
    SDL_Rect rect{x, y, width, height};
    SDL_RenderFillRect(renderer, &rect);
}

void outline(SDL_Renderer* renderer, int x, int y, int width, int height, Color color) {
    set_color(renderer, color);
    SDL_Rect rect{x, y, width, height};
    SDL_RenderDrawRect(renderer, &rect);
}

std::array<std::uint8_t, 7> glyph(char input) {
    const char c = static_cast<char>(std::tolower(static_cast<unsigned char>(input)));
    static const std::unordered_map<char, std::array<std::uint8_t, 7>> map{
        {'a', {14,17,17,31,17,17,17}}, {'b', {30,17,17,30,17,17,30}},
        {'c', {14,17,16,16,16,17,14}}, {'d', {30,17,17,17,17,17,30}},
        {'e', {31,16,16,30,16,16,31}}, {'f', {31,16,16,30,16,16,16}},
        {'g', {14,17,16,23,17,17,15}}, {'h', {17,17,17,31,17,17,17}},
        {'i', {14,4,4,4,4,4,14}}, {'j', {7,2,2,2,18,18,12}},
        {'k', {17,18,20,24,20,18,17}}, {'l', {16,16,16,16,16,16,31}},
        {'m', {17,27,21,21,17,17,17}}, {'n', {17,25,21,19,17,17,17}},
        {'o', {14,17,17,17,17,17,14}}, {'p', {30,17,17,30,16,16,16}},
        {'q', {14,17,17,17,21,18,13}}, {'r', {30,17,17,30,20,18,17}},
        {'s', {15,16,16,14,1,1,30}}, {'t', {31,4,4,4,4,4,4}},
        {'u', {17,17,17,17,17,17,14}}, {'v', {17,17,17,17,17,10,4}},
        {'w', {17,17,17,21,21,21,10}}, {'x', {17,17,10,4,10,17,17}},
        {'y', {17,17,10,4,4,4,4}}, {'z', {31,1,2,4,8,16,31}},
        {'0', {14,17,19,21,25,17,14}}, {'1', {4,12,4,4,4,4,14}},
        {'2', {14,17,1,2,4,8,31}}, {'3', {30,1,1,14,1,1,30}},
        {'4', {2,6,10,18,31,2,2}}, {'5', {31,16,16,30,1,1,30}},
        {'6', {14,16,16,30,17,17,14}}, {'7', {31,1,2,4,8,8,8}},
        {'8', {14,17,17,14,17,17,14}}, {'9', {14,17,17,15,1,1,14}},
        {'.', {0,0,0,0,0,12,12}}, {',', {0,0,0,0,4,4,8}},
        {':', {0,12,12,0,12,12,0}}, {';', {0,12,12,0,4,4,8}},
        {'-', {0,0,0,31,0,0,0}}, {'+', {0,4,4,31,4,4,0}},
        {'/', {1,2,2,4,8,8,16}}, {'?', {14,17,1,2,4,0,4}},
        {'!', {4,4,4,4,4,0,4}}, {'#', {10,31,10,10,31,10,0}},
        {'=', {0,31,0,31,0,0,0}}, {'_', {0,0,0,0,0,0,31}},
        {' ', {0,0,0,0,0,0,0}}, {'<', {2,4,8,16,8,4,2}},
        {'>', {8,4,2,1,2,4,8}}, {'(', {2,4,8,8,8,4,2}},
        {')', {8,4,2,2,2,4,8}}, {'|', {4,4,4,4,4,4,4}},
        {'\'', {4,4,8,0,0,0,0}}
    };
    const auto found = map.find(c);
    return found == map.end() ? map.at('?') : found->second;
}

int draw_text(SDL_Renderer* renderer, std::string text, int x, int y, int scale, Color color, int max_width = 0) {
    const int start_x = x;
    const int advance = 6 * scale;
    set_color(renderer, color);
    for (const char c : text) {
        if (c == '\n' || (max_width > 0 && x + 5 * scale > start_x + max_width)) {
            x = start_x;
            y += 9 * scale;
            if (c == '\n') continue;
        }
        const auto rows = glyph(c);
        for (int row = 0; row < 7; ++row) {
            for (int column = 0; column < 5; ++column) {
                if (rows[static_cast<std::size_t>(row)] & (1U << (4 - column))) {
                    SDL_Rect pixel{x + column * scale, y + row * scale, scale, scale};
                    SDL_RenderFillRect(renderer, &pixel);
                }
            }
        }
        x += advance;
    }
    return y + 7 * scale;
}

void piece_shape(SDL_Renderer* renderer, char piece, int x, int y, int size) {
    if (piece == '.') return;
    const bool white = std::isupper(static_cast<unsigned char>(piece));
    const Color face = white ? pale : Color{30, 43, 39};
    const Color shade = white ? Color{63, 95, 79} : Color{8, 15, 14};
    const Color edge = white ? Color{242, 209, 137} : mint;
    const int u = std::max(2, size / 18);
    const int cx = x + size / 2;
    const int base_y = y + size - 3 * u;
    auto block = [&](int px, int py, int w, int h, Color color) {
        fill(renderer, px, py, w, h, color);
    };
    block(x + size / 4, base_y, size / 2, 2 * u, shade);
    block(x + size / 5, base_y + 2 * u, size * 3 / 5, u, edge);

    const char type = static_cast<char>(std::tolower(static_cast<unsigned char>(piece)));
    if (type == 'p') {
        block(cx - 2 * u, y + size / 4, 4 * u, 4 * u, shade);
        block(cx - u, y + size / 4 + u, 2 * u, 2 * u, face);
        block(cx - 3 * u, y + size / 2, 6 * u, size / 4, edge);
        block(cx - 2 * u, y + size / 2 + u, 4 * u, size / 5, face);
    } else if (type == 'r') {
        block(cx - 4 * u, y + size / 4, 8 * u, 3 * u, edge);
        block(cx - 3 * u, y + size / 4 + 3 * u, 6 * u, size / 3, face);
        block(cx - 4 * u, y + size / 2 + 2 * u, 8 * u, size / 5, shade);
    } else if (type == 'n') {
        block(cx - 3 * u, y + size / 4, 5 * u, 4 * u, edge);
        block(cx, y + size / 4 - u, 3 * u, 3 * u, face);
        block(cx + u, y + size / 2, u, u, shade);
        block(cx - 2 * u, y + size / 2 + 2 * u, 5 * u, 2 * u, face);
    } else if (type == 'b') {
        block(cx - u, y + size / 5, 2 * u, 2 * u, edge);
        block(cx - 2 * u, y + size / 5 + 2 * u, 4 * u, 5 * u, face);
        block(cx - u, y + size / 3, 2 * u, 3 * u, shade);
        block(cx - 3 * u, y + size / 2 + u, 6 * u, u, edge);
    } else if (type == 'q') {
        block(cx - 4 * u, y + size / 4 + 2 * u, 8 * u, 2 * u, edge);
        block(cx - 3 * u, y + size / 3 + 4 * u, 6 * u, 4 * u, face);
        block(cx - 4 * u, y + size / 5, 2 * u, 2 * u, edge);
        block(cx - u, y + size / 6, 2 * u, 2 * u, edge);
        block(cx + 2 * u, y + size / 5, 2 * u, 2 * u, edge);
    } else {
        block(cx - 3 * u, y + size / 4 + 2 * u, 6 * u, 3 * u, edge);
        block(cx - 2 * u, y + size / 3 + 4 * u, 4 * u, 3 * u, face);
        block(cx - u, y + size / 6, 2 * u, 4 * u, edge);
        block(cx - 3 * u, y + size / 6 + u, 6 * u, 2 * u, edge);
    }
    outline(renderer, cx - size / 3, y + size / 5, 2 * size / 3, size * 3 / 5, shade);
}

void draw_piece_list(SDL_Renderer* renderer, const std::vector<char>& pieces, int x, int y, int cell,
                     int max_pieces = 12) {
    int shown = 0;
    for (const char piece : pieces) {
        if (shown >= max_pieces) break;
        piece_shape(renderer, piece, x + shown * cell, y, cell);
        ++shown;
    }
    if (pieces.size() > static_cast<std::size_t>(max_pieces)) {
        draw_text(renderer, "+", x + max_pieces * cell, y + cell / 3, 1, amber);
    }
}

void draw_board(SDL_Renderer* renderer, const GameView& view, int x, int y, int size, float animation,
                std::optional<int> selected_square, const std::vector<int>& legal_destinations) {
    const int cell = size / 8;
    const std::string& uci = view.history.empty() ? std::string{} : view.history.back().uci;
    int last_from = -1;
    int last_to = -1;
    if (uci.size() >= 4 && chess::Square::is_valid_string_sq(std::string_view(uci).substr(0, 2)) &&
        chess::Square::is_valid_string_sq(std::string_view(uci).substr(2, 2))) {
        last_from = chess::Square(std::string_view(uci).substr(0, 2)).index();
        last_to = chess::Square(std::string_view(uci).substr(2, 2)).index();
    }

    for (int rank = 7; rank >= 0; --rank) {
        for (int file = 0; file < 8; ++file) {
            const int index = rank * 8 + file;
            const int px = x + file * cell;
            const int py = y + (7 - rank) * cell;
            const bool pale_square = (file + rank) % 2 == 1;
            Color square = pale_square ? light_square : dark_square;
            if (index == last_from || index == last_to) {
                square = pale_square ? Color{179, 160, 91} : Color{105, 119, 62};
            }
            if (selected_square && index == *selected_square) square = Color{227, 190, 91};
            fill(renderer, px, py, cell, cell, square);
            if (file == 0) draw_text(renderer, std::to_string(rank + 1), px + 4, py + 4, 1, pale);
            if (rank == 0) draw_text(renderer, std::string(1, static_cast<char>('a' + file)), px + cell - 11, py + cell - 13, 1, pale);
            if (std::find(legal_destinations.begin(), legal_destinations.end(), index) != legal_destinations.end()) {
                const int dot = std::max(8, cell / 7);
                fill(renderer, px + (cell - dot) / 2, py + (cell - dot) / 2, dot, dot, Color{37, 54, 38, 180});
            }
            if (!(animation >= 0.0F && animation < 1.0F && index == last_to)) {
                piece_shape(renderer, view.pieces[static_cast<std::size_t>(index)], px + cell / 8, py + cell / 8, cell * 3 / 4);
            }
        }
    }
    if (animation >= 0.0F && animation < 1.0F && last_from >= 0 && last_to >= 0) {
        const auto from_file = last_from % 8;
        const auto from_rank = last_from / 8;
        const auto to_file = last_to % 8;
        const auto to_rank = last_to / 8;
        const float start_x = static_cast<float>(x + from_file * cell + cell / 8);
        const float start_y = static_cast<float>(y + (7 - from_rank) * cell + cell / 8);
        const float end_x = static_cast<float>(x + to_file * cell + cell / 8);
        const float end_y = static_cast<float>(y + (7 - to_rank) * cell + cell / 8);
        const int moving_x = static_cast<int>(start_x + (end_x - start_x) * animation);
        const int moving_y = static_cast<int>(start_y + (end_y - start_y) * animation);
        piece_shape(renderer, view.pieces[static_cast<std::size_t>(last_to)], moving_x, moving_y, cell * 3 / 4);
    }
    outline(renderer, x - 3, y - 3, size + 6, size + 6, mint);
}

struct UiLayout {
    SDL_Rect input_panel{};
    SDL_Rect history_panel{};
    SDL_Rect move_field{};
    SDL_Rect submit_button{};
    SDL_Rect claim_button{};
    SDL_Rect undo_button{};
    SDL_Rect restart_button{};
    int board_x = 0;
    int board_y = 0;
    int board_size = 0;
};

UiLayout make_layout(int width, int height) {
    constexpr int margin = 26;
    constexpr int gap = 18;
    constexpr int top = 108;
    constexpr int bottom = 30;
    const int left_width = std::max(216, std::min(250, width / 6));
    const int right_width = std::max(260, std::min(350, width / 4));
    int board_size = std::min(height - top - bottom, width - margin * 2 - left_width - right_width - gap * 2);
    board_size = std::max(256, board_size / 8 * 8);
    const int board_y = top + std::max(0, (height - top - bottom - board_size) / 2);
    const int board_x = margin + left_width + gap;
    const int right_x = board_x + board_size + gap;
    const int actual_right_width = std::max(220, width - right_x - margin);

    UiLayout layout;
    layout.input_panel = {margin, board_y, left_width, board_size};
    layout.history_panel = {right_x, board_y, actual_right_width, board_size};
    layout.board_x = board_x;
    layout.board_y = board_y;
    layout.board_size = board_size;
    layout.move_field = {margin + 14, board_y + 136, left_width - 28, 46};
    layout.submit_button = {margin + 14, board_y + 194, left_width - 28, 38};
    layout.claim_button = {margin + 14, board_y + board_size - 98, left_width - 28, 36};
    layout.undo_button = {margin + 14, board_y + board_size - 48, (left_width - 36) / 2, 34};
    layout.restart_button = {margin + 22 + (left_width - 36) / 2, board_y + board_size - 48,
                             (left_width - 36) / 2, 34};
    return layout;
}

bool contains(const SDL_Rect& rect, int x, int y) {
    return x >= rect.x && x < rect.x + rect.w && y >= rect.y && y < rect.y + rect.h;
}

void draw_button(SDL_Renderer* renderer, const SDL_Rect& rect, const std::string& label, bool hover,
                 bool enabled = true) {
    const Color base = enabled ? (hover ? Color{70, 92, 57} : Color{53, 73, 47}) : Color{39, 48, 42};
    fill(renderer, rect.x, rect.y, rect.w, rect.h, base);
    outline(renderer, rect.x, rect.y, rect.w, rect.h, enabled ? mint : line);
    const Color ink = enabled ? pale : muted;
    const int text_width = static_cast<int>(label.size()) * 6;
    draw_text(renderer, label, rect.x + std::max(4, (rect.w - text_width) / 2), rect.y + (rect.h - 7) / 2,
              1, ink, rect.w - 8);
}

void draw_history(SDL_Renderer* renderer, const GameView& view, const UiLayout& layout, int scroll) {
    const auto& panel_rect = layout.history_panel;
    fill(renderer, panel_rect.x, panel_rect.y, panel_rect.w, panel_rect.h, panel);
    outline(renderer, panel_rect.x, panel_rect.y, panel_rect.w, panel_rect.h, line);
    draw_text(renderer, "move history", panel_rect.x + 14, panel_rect.y + 17, 2, pale);
    draw_text(renderer, "white", panel_rect.x + 14, panel_rect.y + 47, 1, muted);
    const int capture_limit = std::max(1, (panel_rect.w - 82) / 18);
    draw_piece_list(renderer, view.captured_by_white, panel_rect.x + 58, panel_rect.y + 38, 18, capture_limit);
    draw_text(renderer, "black", panel_rect.x + 14, panel_rect.y + 70, 1, muted);
    draw_piece_list(renderer, view.captured_by_black, panel_rect.x + 58, panel_rect.y + 61, 18, capture_limit);
    fill(renderer, panel_rect.x + 12, panel_rect.y + 91, panel_rect.w - 24, 1, line);

    const int row_height = 28;
    const int rows_y = panel_rect.y + 119;
    const int visible_rows = std::max(1, (panel_rect.h - 130) / row_height);
    const int total_rows = static_cast<int>((view.history.size() + 1) / 2);
    const int max_scroll = std::max(0, total_rows - visible_rows);
    const int end = std::max(0, total_rows - std::clamp(scroll, 0, max_scroll));
    const int begin = std::max(0, end - visible_rows);
    const int number_width = 34;
    const int move_width = std::max(46, (panel_rect.w - 24 - number_width) / 2);
    const int number_x = panel_rect.x + 12;
    const int white_x = number_x + number_width;
    const int black_x = white_x + move_width;
    draw_text(renderer, "no", number_x + 4, panel_rect.y + 101, 1, muted);
    draw_text(renderer, "white", white_x + 7, panel_rect.y + 101, 1, muted);
    draw_text(renderer, "black", black_x + 7, panel_rect.y + 101, 1, muted);

    if (total_rows == 0) {
        draw_text(renderer, "no moves yet", panel_rect.x + 16, rows_y + 6, 1, muted);
        return;
    }

    for (int row = begin; row < end; ++row) {
        const int y = rows_y + (row - begin) * row_height;
        const std::size_t white_move = static_cast<std::size_t>(row * 2);
        const std::size_t black_move = white_move + 1;
        const bool white_last = white_move + 1 == view.history.size();
        const bool black_last = black_move + 1 == view.history.size();
        if (white_last || black_last) fill(renderer, panel_rect.x + 8, y - 2, panel_rect.w - 16, row_height, Color{43, 58, 43});
        draw_text(renderer, std::to_string(row + 1), number_x + 4, y + 6, 1, muted);
        draw_text(renderer, view.history[white_move].san, white_x + 7, y + 6, 1, white_last ? amber : pale, move_width - 10);
        if (black_move < view.history.size()) {
            draw_text(renderer, view.history[black_move].san, black_x + 7, y + 6, 1, black_last ? amber : pale, move_width - 10);
        }
    }
}

void draw_ui(SDL_Renderer* renderer, const GameView& view, const UiLayout& layout, int width, int height,
             float animation, const std::optional<int>& selected_square,
             const std::vector<int>& legal_destinations, const std::string& input, std::size_t cursor,
             bool input_focused, bool cursor_visible, const std::string& message, int history_scroll,
             int mouse_x, int mouse_y) {
    fill(renderer, 0, 0, width, height, background);
    draw_text(renderer, "terminal chess", 26, 20, 3, mint);
    draw_text(renderer, "retro chess room", 28, 54, 1, muted);
    fill(renderer, 26, 82, width - 52, 2, line);

    fill(renderer, layout.input_panel.x, layout.input_panel.y, layout.input_panel.w, layout.input_panel.h, panel);
    outline(renderer, layout.input_panel.x, layout.input_panel.y, layout.input_panel.w, layout.input_panel.h, line);
    draw_text(renderer, "enter a move", layout.input_panel.x + 14, layout.input_panel.y + 17, 2, pale);
    draw_text(renderer, view.status, layout.input_panel.x + 14, layout.input_panel.y + 49, 1,
              view.in_check ? amber : mint, layout.input_panel.w - 26);
    draw_text(renderer, "game " + std::to_string(view.fullmove_number), layout.input_panel.x + 14,
              layout.input_panel.y + 72, 1, muted);
    draw_text(renderer, "last move  " + (view.last_move.empty() ? std::string("-") : view.last_move),
              layout.input_panel.x + 14, layout.input_panel.y + 88, 1, amber, layout.input_panel.w - 26);
    fill(renderer, layout.input_panel.x + 14, layout.input_panel.y + 112, layout.input_panel.w - 28, 1, line);

    draw_text(renderer, "SAN or UCI", layout.input_panel.x + 14, layout.input_panel.y + 120, 1, muted);
    fill(renderer, layout.move_field.x, layout.move_field.y, layout.move_field.w, layout.move_field.h, background);
    outline(renderer, layout.move_field.x, layout.move_field.y, layout.move_field.w, layout.move_field.h,
            input_focused ? mint : line);
    if (input.empty()) {
        draw_text(renderer, "e.g. e4 or e2e4", layout.move_field.x + 8, layout.move_field.y + 18, 1, muted,
                  layout.move_field.w - 16);
    } else {
        const std::size_t max_chars = static_cast<std::size_t>(std::max(1, (layout.move_field.w - 18) / 6));
        const std::size_t start = cursor > max_chars ? cursor - max_chars : 0;
        const auto visible = input.substr(start, max_chars);
        draw_text(renderer, visible, layout.move_field.x + 8, layout.move_field.y + 18, 1, pale,
                  layout.move_field.w - 16);
        if (input_focused && cursor_visible) {
            const int caret_x = layout.move_field.x + 8 + static_cast<int>(cursor - start) * 6;
            fill(renderer, caret_x, layout.move_field.y + 13, 2, 17, mint);
        }
    }
    draw_button(renderer, layout.submit_button, "play move", contains(layout.submit_button, mouse_x, mouse_y));

    const SDL_Rect message_clip{layout.input_panel.x + 12, layout.input_panel.y + 244,
                                layout.input_panel.w - 24, std::max(24, layout.input_panel.h - 375)};
    SDL_RenderSetClipRect(renderer, &message_clip);
    draw_text(renderer, message, message_clip.x, message_clip.y, 1, message.empty() ? muted : amber,
              message_clip.w);
    SDL_RenderSetClipRect(renderer, nullptr);

    if (view.can_claim_draw) {
        draw_button(renderer, layout.claim_button, "claim draw",
                    contains(layout.claim_button, mouse_x, mouse_y));
    }
    draw_button(renderer, layout.undo_button, "undo", contains(layout.undo_button, mouse_x, mouse_y));
    draw_button(renderer, layout.restart_button, "new game", contains(layout.restart_button, mouse_x, mouse_y));

    draw_board(renderer, view, layout.board_x, layout.board_y, layout.board_size, animation,
               selected_square, legal_destinations);
    draw_history(renderer, view, layout, history_scroll);

    draw_text(renderer, "enter plays the move. click a piece then its square. esc closes the window.",
              28, height - 23, 1, muted);
}

std::string square_name(int index) {
    std::string name;
    name.push_back(static_cast<char>('a' + index % 8));
    name.push_back(static_cast<char>('1' + index / 8));
    return name;
}

bool is_white_piece(char piece) {
    return piece >= 'A' && piece <= 'Z';
}

}

int run_gui(GameSession& game) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) != 0) {
        std::cerr << "could not start SDL: " << SDL_GetError() << '\n';
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("terminal chess", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                          1440, 900, SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "could not create the window: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }
    SDL_SetWindowMinimumSize(window, 1100, 700);

    SDL_Renderer* renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (!renderer) {
        std::cerr << "could not create the renderer: " << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    CommandProcessor commands(game);
    std::string input;
    std::size_t cursor = 0;
    std::string message = "enter a move on the left or click two squares.";
    std::optional<int> selected_square;
    std::vector<int> legal_destinations;
    bool input_focused = true;
    bool running = true;
    int history_scroll = 0;
    int mouse_x = 0;
    int mouse_y = 0;
    bool animation_active = false;
    Uint32 animation_started = 0;

    SDL_StartTextInput();
    auto execute_input = [&](const std::string& value) {
        if (value.empty()) return;
        const auto move_count = game.view().history.size();
        const auto result = commands.execute(value);
        message = result.output;
        if (result.action == CommandAction::quit) {
            running = false;
            return;
        }
        if (!result.changed) return;

        const auto next_view = game.view();
        if (next_view.history.size() > move_count) {
            animation_active = true;
            animation_started = SDL_GetTicks();
        }
        selected_square.reset();
        legal_destinations.clear();
        history_scroll = 0;
        input.clear();
        cursor = 0;
    };

    while (running) {
        int width = 0;
        int height = 0;
        SDL_GetWindowSize(window, &width, &height);
        const auto layout = make_layout(width, height);
        SDL_SetTextInputRect(&layout.move_field);

        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_TEXTINPUT && input_focused) {
                const std::string typed = event.text.text;
                if (input.size() + typed.size() <= 48) {
                    input.insert(cursor, typed);
                    cursor += typed.size();
                    message.clear();
                }
            } else if (event.type == SDL_KEYDOWN && input_focused) {
                switch (event.key.keysym.sym) {
                    case SDLK_RETURN:
                    case SDLK_KP_ENTER:
                        execute_input(input);
                        break;
                    case SDLK_BACKSPACE:
                        if (cursor > 0) {
                            input.erase(cursor - 1, 1);
                            --cursor;
                        }
                        break;
                    case SDLK_DELETE:
                        if (cursor < input.size()) input.erase(cursor, 1);
                        break;
                    case SDLK_LEFT:
                        if (cursor > 0) --cursor;
                        break;
                    case SDLK_RIGHT:
                        if (cursor < input.size()) ++cursor;
                        break;
                    case SDLK_HOME:
                        cursor = 0;
                        break;
                    case SDLK_END:
                        cursor = input.size();
                        break;
                    case SDLK_ESCAPE:
                        if (!input.empty()) {
                            input.clear();
                            cursor = 0;
                        } else if (selected_square) {
                            selected_square.reset();
                            legal_destinations.clear();
                        } else {
                            running = false;
                        }
                        break;
                    default:
                        break;
                }
            } else if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                if (selected_square) {
                    selected_square.reset();
                    legal_destinations.clear();
                } else {
                    running = false;
                }
            } else if (event.type == SDL_MOUSEMOTION) {
                mouse_x = event.motion.x;
                mouse_y = event.motion.y;
            } else if (event.type == SDL_MOUSEWHEEL) {
                SDL_GetMouseState(&mouse_x, &mouse_y);
                if (contains(layout.history_panel, mouse_x, mouse_y)) {
                    history_scroll = std::max(0, history_scroll - event.wheel.y * 3);
                }
            } else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT) {
                mouse_x = event.button.x;
                mouse_y = event.button.y;
                if (contains(layout.move_field, mouse_x, mouse_y)) {
                    input_focused = true;
                    cursor = input.size();
                } else if (contains(layout.submit_button, mouse_x, mouse_y)) {
                    input_focused = true;
                    execute_input(input);
                } else if (contains(layout.undo_button, mouse_x, mouse_y)) {
                    execute_input("undo");
                } else if (contains(layout.restart_button, mouse_x, mouse_y)) {
                    execute_input("restart");
                } else if (contains(layout.claim_button, mouse_x, mouse_y) && game.view().can_claim_draw) {
                    execute_input("claim");
                } else if (mouse_x >= layout.board_x && mouse_x < layout.board_x + layout.board_size &&
                           mouse_y >= layout.board_y && mouse_y < layout.board_y + layout.board_size) {
                    input_focused = false;
                    const int cell = layout.board_size / 8;
                    const int file = (mouse_x - layout.board_x) / cell;
                    const int rank = 7 - (mouse_y - layout.board_y) / cell;
                    const int target = rank * 8 + file;
                    const auto current = game.view();
                    const char piece = current.pieces[static_cast<std::size_t>(target)];
                    const bool own_piece = piece != '.' && is_white_piece(piece) == current.white_to_move;

                    if (own_piece) {
                        selected_square = target;
                        legal_destinations = game.legal_destinations(target);
                        message = legal_destinations.empty() ? "this piece has no legal moves right now." : "click its destination.";
                    } else if (selected_square) {
                        std::string move = square_name(*selected_square) + square_name(target);
                        const char moving_piece = current.pieces[static_cast<std::size_t>(*selected_square)];
                        const bool white_pawn = moving_piece == 'P';
                        const bool black_pawn = moving_piece == 'p';
                        if ((white_pawn && rank == 7) || (black_pawn && rank == 0)) move.push_back('q');
                        execute_input(move);
                    }
                } else {
                    input_focused = false;
                }
            }
        }

        const auto current_view = game.view();
        const Uint32 elapsed = SDL_GetTicks() - animation_started;
        const float animation = animation_active ? std::min(1.0F, static_cast<float>(elapsed) / 260.0F) : 1.0F;
        if (animation >= 1.0F) animation_active = false;
        draw_ui(renderer, current_view, layout, width, height, animation, selected_square,
                legal_destinations, input, cursor, input_focused, (SDL_GetTicks() / 450) % 2 == 0,
                message, history_scroll, mouse_x, mouse_y);
        set_color(renderer, Color{4, 8, 8, 24});
        for (int y = 0; y < height; y += 5) {
            SDL_Rect scanline{0, y, width, 1};
            SDL_RenderFillRect(renderer, &scanline);
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(1);
    }

    SDL_StopTextInput();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

}
