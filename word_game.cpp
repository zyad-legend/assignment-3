#include "word_game.h"
#include <iostream>
#include <fstream>
#include <cctype>
#include <limits>
#include <random>

WordBoard::WordBoard()
    : bgf::Board<char>(3, 3, ' ')
{
    load_dictionary();
}

void WordBoard::load_dictionary()
{
    std::ifstream file("dic.txt");
    std::string word;
    while (file >> word)
    {
        if (word.size() == 3)
        {
            for (char& ch : word)
                ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
            dictionary.insert(word);
        }
    }

    // قاموس احتياطي مدمج لضمان عمل اللعبة حتى بدون ملف dic.txt
    if (dictionary.empty())
    {
        const std::vector<std::string> fallback = {
            "CAT", "DOG", "BAT", "RAT", "HAT", "MAT", "SAT", "SUN", "RUN", "FUN",
            "PEN", "TEN", "MEN", "HEN", "RED", "BED", "BOX", "FOX", "BOY", "TOY",
            "JOY", "CAR", "BAR", "FAR", "JAR", "WAR", "WIN", "PIN", "TIN", "BIN",
            "TOP", "POP", "MOP", "HOP", "CUP", "PUP", "BUS", "ICE", "AGE", "APE",
            "ARE", "ARM", "ART", "ASK", "BAD", "BAG", "BIG", "BIT", "BUG", "BUT",
            "BUY", "CAN", "CAP", "COW", "CRY", "CUT", "DAY", "DRY", "EAR", "EAT",
            "EGG", "END", "EYE", "FAN", "FAT", "FLY", "FOR", "GET", "GOT", "GUN",
            "HAD", "HAS", "HER", "HIM", "HIS", "HIT", "HOT", "HOW", "HUT", "INK",
            "JOB", "KEY", "KID", "LAW", "LAY", "LEG", "LET", "LIE", "LIP", "LOG",
            "LOT", "LOW", "MAN", "MAP", "MAY", "MIX", "MUD", "NET", "NEW", "NOT",
            "NOW", "NUT", "OFF", "OLD", "ONE", "OUR", "OUT", "OWL", "OWN", "PAY",
            "PET", "PIG", "POT", "PUT", "RAW", "ROW", "SAD", "SAY", "SEA", "SEE",
            "SET", "SHE", "SIT", "SIX", "SKY", "SON", "SUS", "TEA", "THE", "TIE",
            "TOO", "TRY", "TWO", "USE", "VAN", "WAY", "WET", "WHO", "WHY", "YES",
            "YET", "YOU", "ZOO"
        };
        dictionary.insert(fallback.begin(), fallback.end());
    }
}

bool WordBoard::is_valid_word(const std::string& word) const
{
    return dictionary.find(word) != dictionary.end();
}

bool WordBoard::has_any_word() const
{
    for (int i = 0; i < 3; i++)
    {
        // فحص الصفوف (من اليسار لليمين ومن اليمين لليسار)
        if (board[i][0] != ' ' && board[i][1] != ' ' && board[i][2] != ' ')
        {
            std::string r1{ board[i][0], board[i][1], board[i][2] };
            std::string r2{ board[i][2], board[i][1], board[i][0] };
            if (is_valid_word(r1) || is_valid_word(r2)) return true;
        }

        // فحص الأعمدة
        if (board[0][i] != ' ' && board[1][i] != ' ' && board[2][i] != ' ')
        {
            std::string c1{ board[0][i], board[1][i], board[2][i] };
            std::string c2{ board[2][i], board[1][i], board[0][i] };
            if (is_valid_word(c1) || is_valid_word(c2)) return true;
        }
    }

    // القطر الرئيسي
    if (board[0][0] != ' ' && board[1][1] != ' ' && board[2][2] != ' ')
    {
        std::string d1{ board[0][0], board[1][1], board[2][2] };
        std::string d2{ board[2][2], board[1][1], board[0][0] };
        if (is_valid_word(d1) || is_valid_word(d2)) return true;
    }

    // القطر الفرعي
    if (board[0][2] != ' ' && board[1][1] != ' ' && board[2][0] != ' ')
    {
        std::string d1{ board[0][2], board[1][1], board[2][0] };
        std::string d2{ board[2][0], board[1][1], board[0][2] };
        if (is_valid_word(d1) || is_valid_word(d2)) return true;
    }

    return false;
}

bool WordBoard::update_board(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!in_bounds(x, y))
        return false;
    if (board[x][y] != ' ')
        return false;
    if (letter < 'A' || letter > 'Z')
        return false;

    board[x][y] = letter;
    n_moves++;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == ' ')
        return false;

    board[x][y] = ' ';
    n_moves--;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>& player) const
{
    // اللاعب الأول رمزه '1' (يلعب في النقلات الفردية) والثاني رمزه '2' (يلعب في النقلات الزوجية)
    bool is_turn_owner = (player.get_symbol() == '1' && n_moves % 2 == 1) ||
        (player.get_symbol() == '2' && n_moves % 2 == 0);

    return is_turn_owner && has_any_word();
}

bool WordBoard::is_draw(const bgf::Player<char>& player) const
{
    return n_moves == 9 && !has_any_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const
{
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char symbol) const
{
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            if (board[i][j] == ' ')
            {
                for (char ch = 'A'; ch <= 'Z'; ch++)
                    moves.emplace_back(i, j, ch);
            }
        }
    }
    return moves;
}

// ==================== Smart AI ====================

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI)
{
}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move()
{
    const bgf::Board<char>* base = this->get_board_ptr();
    if (!base) return std::nullopt;

    auto cloned = base->clone();
    auto* sim = dynamic_cast<WordBoard*>(cloned.get());
    if (!sim) return std::nullopt;

    std::vector<std::pair<int, int>> empty_cells;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            if (sim->get_cell(r, c) == ' ')
                empty_cells.emplace_back(r, c);

    if (empty_cells.empty()) return std::nullopt;

    // 1. البحث عن حركة فوز فورية (تُكمل كلمة من 3 حروف مباشرة)
    for (auto [r, c] : empty_cells)
    {
        for (char ch = 'A'; ch <= 'Z'; ch++)
        {
            bgf::Move<char> m(r, c, ch);
            sim->update_board(m);
            bool wins = sim->is_win(*this);
            sim->undo_move(m);
            if (wins) return m;
        }
    }

    // 2. اختيار حركة آمنة لا تمنح الخصم فوزًا فوريًا في النقلة التالية وتبني نحو كلمة
    char opp_sym = (this->get_symbol() == '1') ? '2' : '1';
    bgf::Player<char> opp_dummy("Opp", opp_sym, bgf::PlayerType::HUMAN);

    std::vector<bgf::Move<char>> safe_moves;
    const std::string common_letters = "ETAOINSRHLDCUMFPGWYBVKXJQZ";

    for (auto [r, c] : empty_cells)
    {
        for (char ch : common_letters)
        {
            bgf::Move<char> m(r, c, ch);
            sim->update_board(m);

            bool opp_can_win = false;
            for (auto [r2, c2] : empty_cells)
            {
                if (r2 == r && c2 == c) continue;
                for (char ch2 = 'A'; ch2 <= 'Z'; ch2++)
                {
                    bgf::Move<char> m2(r2, c2, ch2);
                    sim->update_board(m2);
                    if (sim->is_win(opp_dummy))
                        opp_can_win = true;
                    sim->undo_move(m2);
                    if (opp_can_win) break;
                }
                if (opp_can_win) break;
            }

            sim->undo_move(m);
            if (!opp_can_win)
            {
                safe_moves.push_back(m);
                break; // يكفي حرف آمن واحد لكل خانة لتسريع القرار
            }
        }
    }

    if (!safe_moves.empty())
    {
        std::mt19937 rng{ std::random_device{}() };
        std::uniform_int_distribution<int> dist(0, static_cast<int>(safe_moves.size()) - 1);
        return safe_moves[dist(rng)];
    }

    return bgf::Move<char>(empty_cells[0].first, empty_cells[0].second, 'E');
}

// ==================== UI ====================

WordUI::WordUI()
    : bgf::ConsoleUI<char>(3)
{
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordUI::setup_players()
{
    std::string name1 = prompt_player_name("Player 1");
    bgf::PlayerType type1 = prompt_player_type("Player 1");

    std::string name2 = prompt_player_name("Player 2");
    bgf::PlayerType type2 = prompt_player_type("Player 2");

    auto make_player = [](const std::string& name, char sym, bgf::PlayerType type)
        -> std::shared_ptr<bgf::Player<char>>
        {
            if (type == bgf::PlayerType::HUMAN)
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            if (type == bgf::PlayerType::AI)
                return std::make_shared<WordSmartPlayer>(name, sym);
            return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        };

    return { make_player(name1, '1', type1), make_player(name2, '2', type2) };
}

std::optional<bgf::Move<char>> WordUI::get_human_move(const bgf::Player<char>& player)
{
    int x, y;
    char letter;
    const bgf::Board<char>* game_board = player.get_board_ptr();

    while (true)
    {
        std::cout << "\n" << player.get_name() << ", enter row (0-2), column (0-2) and letter (A-Z): ";

        if (!(std::cin >> x >> y >> letter))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid input!\n";
            continue;
        }

        if (x < 0 || x > 2 || y < 0 || y > 2)
        {
            std::cout << "Position must be between 0 and 2!\n";
            continue;
        }

        letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        if (letter < 'A' || letter > 'Z')
        {
            std::cout << "Please enter a valid English letter (A-Z)!\n";
            continue;
        }

        if (game_board && game_board->get_cell(x, y) != ' ')
        {
            std::cout << "This cell is already occupied!\n";
            continue;
        }

        return bgf::Move<char>(x, y, letter);
    }
}