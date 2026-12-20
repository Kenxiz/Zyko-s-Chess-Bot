#include "pgn.h"
#include <cctype>
#include <sstream>

std::string sanForMove(const positionState& pos, const moveType& moveData) {
    char piece = moveData.piece;
    char up = std::toupper(static_cast<unsigned char>(piece));
    std::string san;

    if (moveData.isCastle) {
        san = (fileOf(moveData.toSq) == 6) ? "O-O" : "O-O-O";
    } else {
        bool capture = (moveData.captured != '.') || moveData.isEp;
        std::string pieceLetter = (up == 'P') ? "" : std::string(1, up);
        std::string disambiguation = "";

        if (up != 'P') {
            std::vector<moveType> siblings;

            for (const auto& other : pos.legalMovesList()) {
                if (other.sameMove(moveData)) {
                    continue;
                }

                if (other.toSq == moveData.toSq && std::toupper(static_cast<unsigned char>(other.piece)) == up && other.fromSq != moveData.fromSq) {
                    siblings.push_back(other);
                }
            }

            if (!siblings.empty()) {
                bool sameFile = false;
                bool sameRank = false;

                for (const auto& o : siblings) {
                    if (fileOf(o.fromSq) == fileOf(moveData.fromSq)) {
                        sameFile = true;
                    }

                    if (rankOf(o.fromSq) == rankOf(moveData.fromSq)) {
                        sameRank = true;
                    }
                }

                if (!sameFile) {
                    disambiguation = sqToStr(moveData.fromSq).substr(0, 1);
                } else if (!sameRank) {
                    disambiguation = sqToStr(moveData.fromSq).substr(1, 1);
                } else {
                    disambiguation = sqToStr(moveData.fromSq);
                }
            }

            san = pieceLetter + disambiguation;

            if (capture) {
                san += "x";
            }

            san += sqToStr(moveData.toSq);
        } else {
            san = "";

            if (capture) {
                san += sqToStr(moveData.fromSq).substr(0, 1) + "x";
            }

            san += sqToStr(moveData.toSq);
        }

        if (moveData.promotion) {
            san += "=" + std::string(1, std::toupper(moveData.promotion));
        }
    }

    positionState newPos = pos.makeMove(moveData);
    auto terminal = newPos.terminalState();

    if (terminal && terminal->type == "checkmate") {
        san += "#";
    } else if (newPos.inCheck(newPos.side)) {
        san += "+";
    }

    return san;
}

std::string movesToPgn(const std::vector<std::string>& sanMoves, const std::string& result, const std::map<std::string, std::string>& headers, int lineWidth) {
    std::map<std::string, std::string> defaultHeaders = {
        {"Event", "Self-play"}, {"Site", "Local"}, {"Date", "????.??.??"}, {"Round", "-"}, {"White", "Bot"}, {"Black", "Bot"}, {"Result", result}};

    for (const auto& [k, v] : headers) {
        defaultHeaders[k] = v;
    }

    std::vector<std::string> lines;

    for (const auto& [key, value] : defaultHeaders) {
        lines.push_back("[" + key + " \"" + value + "\"]");
    }

    lines.push_back("");

    std::vector<std::string> movetextParts;

    for (size_t i = 0; i < sanMoves.size(); ++i) {
        if (i % 2 == 0) {
            movetextParts.push_back(std::to_string((i / 2) + 1) + ". " + sanMoves[i]);
        } else {
            movetextParts.back() += " " + sanMoves[i];
        }
    }

    std::string movetext = "";

    for (size_t i = 0; i < movetextParts.size(); ++i) {
        movetext += movetextParts[i];

        if (i + 1 < movetextParts.size()) {
            movetext += " ";
        }
    }

    if (!movetext.empty()) {
        movetext += " " + result;
    } else {
        movetext = result;
    }

    std::string current = "";
    std::istringstream stream(movetext);
    std::string token;

    while (stream >> token) {
        std::string nextText = current.empty() ? token : current + " " + token;

        if (nextText.length() > static_cast<size_t>(lineWidth)) {
            lines.push_back(current);
            current = token;
        } else {
            current = nextText;
        }
    }

    if (!current.empty()) {
        lines.push_back(current);
    }

    std::string finalPgn = "";

    for (size_t i = 0; i < lines.size(); ++i) {
        finalPgn += lines[i];

        if (i + 1 < lines.size()) {
            finalPgn += "\n";
        }
    }

    return finalPgn;
}
