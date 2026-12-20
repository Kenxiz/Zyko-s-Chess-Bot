#include "pgn.h"
#include <cctype>
#include <sstream>

std::string san_for_move(const Position& pos, const Move& move) {
    char piece = move.piece;
    char up = std::toupper(static_cast<unsigned char>(piece));
    std::string san;

    if (move.is_castle) {
        san = (file_of(move.to_sq) == 6) ? "O-O" : "O-O-O";
    } else {
        bool capture = (move.captured != '.') || move.is_ep;
        std::string piece_letter = (up == 'P') ? "" : std::string(1, up);
        std::string disambiguation = "";

        if (up != 'P') {
            std::vector<Move> siblings;
            for (const auto& other : pos.legal_moves_list()) {
                if (other.same_move(move)) continue;
                if (other.to_sq == move.to_sq &&
                    std::toupper(static_cast<unsigned char>(other.piece)) == up &&
                    other.from_sq != move.from_sq) {
                    siblings.push_back(other);
                }
            }
            if (!siblings.empty()) {
                bool same_file = false;
                bool same_rank = false;
                for (const auto& o : siblings) {
                    if (file_of(o.from_sq) == file_of(move.from_sq)) same_file = true;
                    if (rank_of(o.from_sq) == rank_of(move.from_sq)) same_rank = true;
                }
                if (!same_file) disambiguation = sq_to_str(move.from_sq).substr(0, 1);
                else if (!same_rank) disambiguation = sq_to_str(move.from_sq).substr(1, 1);
                else disambiguation = sq_to_str(move.from_sq);
            }
            san = piece_letter + disambiguation;
            if (capture) san += "x";
            san += sq_to_str(move.to_sq);
        } else {
            san = "";
            if (capture) san += sq_to_str(move.from_sq).substr(0, 1) + "x";
            san += sq_to_str(move.to_sq);
        }

        if (move.promotion) san += "=" + std::string(1, std::toupper(move.promotion));
    }

    Position new_pos = pos.make_move(move);
    auto terminal = new_pos.terminal_state();
    if (terminal && terminal->type == "checkmate") san += "#";
    else if (new_pos.in_check(new_pos.side)) san += "+";

    return san;
}

std::string moves_to_pgn(const std::vector<std::string>& san_moves, const std::string& result, 
                         const std::map<std::string, std::string>& headers, int line_width) {
    std::map<std::string, std::string> default_headers = {
        {"Event", "Self-play"}, {"Site", "Local"}, {"Date", "????.??.??"},
        {"Round", "-"}, {"White", "Bot"}, {"Black", "Bot"}, {"Result", result}
    };
    for (const auto& [k, v] : headers) default_headers[k] = v;

    std::vector<std::string> lines;
    for (const auto& [key, value] : default_headers) {
        lines.push_back("[" + key + " \"" + value + "\"]");
    }
    lines.push_back("");

    std::vector<std::string> movetext_parts;
    for (size_t i = 0; i < san_moves.size(); ++i) {
        if (i % 2 == 0) movetext_parts.push_back(std::to_string((i / 2) + 1) + ". " + san_moves[i]);
        else movetext_parts.back() += " " + san_moves[i];
    }
    
    std::string movetext = "";
    for (size_t i = 0; i < movetext_parts.size(); ++i) {
        movetext += movetext_parts[i];
        if (i + 1 < movetext_parts.size()) movetext += " ";
    }
    if (!movetext.empty()) movetext += " " + result;
    else movetext = result;

    std::string current = "";
    std::istringstream stream(movetext);
    std::string token;
    while (stream >> token) {
        std::string next_text = current.empty() ? token : current + " " + token;
        if (next_text.length() > (size_t)line_width) {
            lines.push_back(current);
            current = token;
        } else {
            current = next_text;
        }
    }
    if (!current.empty()) lines.push_back(current);

    std::string final_pgn = "";
    for (size_t i = 0; i < lines.size(); ++i) {
        final_pgn += lines[i];
        if (i + 1 < lines.size()) final_pgn += "\n";
    }
    return final_pgn;
}