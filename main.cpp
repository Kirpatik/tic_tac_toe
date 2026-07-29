#include <algorithm>
#include <array>
#include <charconv>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <random>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace tic_tac_toe
{

using CellIndex = std::size_t;

enum class Mark : char
{
    EMPTY = 0,
    CROSS = 'X',
    NOUGHT = 'O'
};

char to_character(Mark mark) noexcept
{
    switch (mark)
    {
        case Mark::CROSS:
            return 'X';
        case Mark::NOUGHT:
            return 'O';
        case Mark::EMPTY:
            return ' ';
    }

    return '?';
}

Mark opposite_mark(Mark mark)
{
    switch (mark)
    {
        case Mark::CROSS:
            return Mark::NOUGHT;
        case Mark::NOUGHT:
            return Mark::CROSS;
        case Mark::EMPTY:
            break;
    }

    throw std::invalid_argument("Empty mark has no opponent");
}

enum class GameResult
{
    CROSS_WON,
    NOUGHT_WON,
    DRAW
};

class Board final
{
public:
    static constexpr std::size_t SIDE_LENGTH = 3;
    static constexpr std::size_t CELL_COUNT = SIDE_LENGTH * SIDE_LENGTH;

    bool place_mark(CellIndex cell, Mark mark) noexcept
    {
        if (mark == Mark::EMPTY || !is_cell_empty(cell))
        {
            return false;
        }

        _cells[cell] = mark;
        return true;
    }

    bool is_cell_empty(CellIndex cell) const noexcept
    {
        return cell < CELL_COUNT && _cells[cell] == Mark::EMPTY;
    }

    Mark mark_at(CellIndex cell) const
    {
        if (cell >= CELL_COUNT)
        {
            throw std::out_of_range("Board cell index is out of range");
        }

        return _cells[cell];
    }

    std::optional<Mark> winner() const noexcept
    {
        for (const auto& line : WINNING_LINES)
        {
            Mark first = _cells[line[0]];
            if (first != Mark::EMPTY && first == _cells[line[1]] && first == _cells[line[2]])
            {
                return first;
            }
        }

        return std::nullopt;
    }

    bool is_full() const noexcept
    {
        return std::ranges::none_of(_cells,
                                    [](Mark mark)
                                    {
                                        return mark == Mark::EMPTY;
                                    });
    }

    std::vector<CellIndex> available_cells() const
    {
        std::vector<CellIndex> result;
        result.reserve(CELL_COUNT);

        for (CellIndex cell = 0; cell < CELL_COUNT; ++cell)
        {
            if (is_cell_empty(cell))
            {
                result.push_back(cell);
            }
        }

        return result;
    }

    void print(std::ostream& output) const
    {
        for (std::size_t row = 0; row < SIDE_LENGTH; ++row)
        {
            for (std::size_t column = 0; column < SIDE_LENGTH; ++column)
            {
                CellIndex cell = row * SIDE_LENGTH + column;
                output << _display_character(cell);

                if (column + 1 < SIDE_LENGTH)
                {
                    output << " | ";
                }
            }
            output << '\n';
        }
    }

private:
    using WinningLine = std::array<CellIndex, SIDE_LENGTH>;

    static constexpr std::array<WinningLine, 8> WINNING_LINES{
        {WinningLine{0, 1, 2}, WinningLine{3, 4, 5}, WinningLine{6, 7, 8}, WinningLine{0, 3, 6}, WinningLine{1, 4, 7},
         WinningLine{2, 5, 8}, WinningLine{0, 4, 8}, WinningLine{2, 4, 6}}
    };

    std::array<Mark, CELL_COUNT> _cells{};

    char _display_character(CellIndex cell) const noexcept
    {
        if (_cells[cell] != Mark::EMPTY)
        {
            return to_character(_cells[cell]);
        }

        return static_cast<char>('1' + cell);
    }
};

std::string_view trim_ascii_whitespace(std::string_view text) noexcept
{
    auto is_whitespace = [](char character)
    {
        return character == ' ' || character == '\t' || character == '\r' || character == '\n';
    };

    while (!text.empty() && is_whitespace(text.front()))
    {
        text.remove_prefix(1);
    }

    while (!text.empty() && is_whitespace(text.back()))
    {
        text.remove_suffix(1);
    }

    return text;
}

void clear_console()
{
    constexpr std::size_t CLEAR_LINE_COUNT = 48;
    std::cout << std::string(CLEAR_LINE_COUNT, '\n');
}

std::optional<std::string> read_line(std::string_view prompt)
{
    std::cout << prompt << std::flush;

    std::string line;
    if (!std::getline(std::cin, line))
    {
        return std::nullopt;
    }

    return line;
}

std::optional<int> read_integer(std::string_view prompt, int minimum, int maximum)
{
    while (true)
    {
        auto line = read_line(prompt);
        if (!line.has_value())
        {
            return std::nullopt;
        }

        std::string_view text = trim_ascii_whitespace(*line);
        int value = 0;
        auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);

        if (error == std::errc{} && end == text.data() + text.size() && value >= minimum && value <= maximum)
        {
            return value;
        }

        std::cout << "Enter one integer from " << minimum << " to " << maximum << ".\n";
    }
}

std::optional<std::string_view> validate_player_name(std::string_view name) noexcept
{
    constexpr std::size_t MAXIMUM_NAME_LENGTH = 24;

    if (name.empty())
    {
        return "Player name must not be empty.";
    }

    if (name.size() > MAXIMUM_NAME_LENGTH)
    {
        return "Player name must contain at most 24 characters.";
    }

    for (char raw_character : name)
    {
        auto character = static_cast<unsigned char>(raw_character);
        if (character < 32U || character > 126U || character == static_cast<unsigned char>('|'))
        {
            return "Use printable ASCII characters only; '|' is not allowed.";
        }
    }

    return std::nullopt;
}

bool is_reserved_bot_name(std::string_view name) noexcept
{
    return name == "bot_easy" || name == "bot_middle" || name == "bot_hard";
}

std::optional<std::string> read_player_name(std::string_view prompt,
                                            std::optional<std::string_view> forbidden_name = std::nullopt)
{
    while (true)
    {
        auto line = read_line(prompt);
        if (!line.has_value())
        {
            return std::nullopt;
        }

        std::string_view trimmed = trim_ascii_whitespace(*line);
        auto validation_error = validate_player_name(trimmed);

        if (validation_error.has_value())
        {
            std::cout << *validation_error << '\n';
            continue;
        }

        if (forbidden_name.has_value() && trimmed == *forbidden_name)
        {
            std::cout << "Player names must be different.\n";
            continue;
        }

        if (is_reserved_bot_name(trimmed))
        {
            std::cout << "Names bot_easy, bot_middle, and bot_hard are reserved.\n";
            continue;
        }

        return std::string{trimmed};
    }
}

class IPlayer
{
public:
    IPlayer(std::string name, Mark mark) : _name(std::move(name)), _mark(mark)
    {
        if (_name.empty())
        {
            throw std::invalid_argument("Player name must not be empty");
        }

        if (_mark == Mark::EMPTY)
        {
            throw std::invalid_argument("Player mark must not be empty");
        }
    }

    virtual ~IPlayer() = default;

    IPlayer(const IPlayer&) = delete;
    IPlayer& operator=(const IPlayer&) = delete;
    IPlayer(IPlayer&&) = delete;
    IPlayer& operator=(IPlayer&&) = delete;

    const std::string& name() const noexcept
    {
        return _name;
    }

    Mark mark() const noexcept
    {
        return _mark;
    }

    void set_mark(Mark mark)
    {
        if (mark == Mark::EMPTY)
        {
            throw std::invalid_argument("Player mark must not be empty");
        }

        _mark = mark;
    }

    virtual std::optional<CellIndex> choose_move(const Board& board) = 0;

private:
    std::string _name;
    Mark _mark;
};

class HumanPlayer final : public IPlayer
{
public:
    using IPlayer::IPlayer;

    std::optional<CellIndex> choose_move(const Board& board) override
    {
        while (true)
        {
            std::string prompt = name() + " turn (" + to_character(mark()) + "). Choose a free cell [1-9]: ";
            auto position = read_integer(prompt, 1, 9);
            if (!position.has_value())
            {
                return std::nullopt;
            }

            CellIndex cell = static_cast<CellIndex>(*position - 1);
            if (!board.is_cell_empty(cell))
            {
                std::cout << "Cell " << *position << " is already occupied.\n";
                continue;
            }

            return cell;
        }
    }
};

class IBotStrategy
{
public:
    virtual ~IBotStrategy() = default;

    virtual CellIndex choose_move(const Board& board, Mark bot_mark) = 0;
};

class EasyBotStrategy final : public IBotStrategy
{
public:
    explicit EasyBotStrategy(std::mt19937& random_engine) : _random_engine(random_engine)
    {
    }

    CellIndex choose_move(const Board& board, Mark /* bot_mark */) override
    {
        auto available = board.available_cells();
        if (available.empty())
        {
            throw std::logic_error("Easy bot was asked to move on a full board");
        }

        std::uniform_int_distribution<std::size_t> distribution{0, available.size() - 1};
        return available[distribution(_random_engine)];
    }

private:
    std::mt19937& _random_engine;
};

class HardBotStrategy final : public IBotStrategy
{
public:
    CellIndex choose_move(const Board& board, Mark bot_mark) override
    {
        int best_score = std::numeric_limits<int>::min();
        std::optional<CellIndex> best_move;

        for (CellIndex cell : PREFERRED_MOVE_ORDER)
        {
            if (!board.is_cell_empty(cell))
            {
                continue;
            }

            Board next_board = board;
            std::ignore = next_board.place_mark(cell, bot_mark);
            int score = minimax(next_board, opposite_mark(bot_mark), bot_mark, 1, std::numeric_limits<int>::min(),
                                std::numeric_limits<int>::max());

            if (score > best_score)
            {
                best_score = score;
                best_move = cell;
            }
        }

        if (!best_move.has_value())
        {
            throw std::logic_error("Hard bot was asked to move on a full board");
        }

        return *best_move;
    }

private:
    static constexpr std::array<CellIndex, Board::CELL_COUNT> PREFERRED_MOVE_ORDER{4, 0, 2, 6, 8, 1, 3, 5, 7};

    static int minimax(const Board& board, Mark current_mark, Mark bot_mark, int depth, int alpha, int beta)
    {
        if (auto winning_mark = board.winner(); winning_mark.has_value())
        {
            return *winning_mark == bot_mark ? 10 - depth : depth - 10;
        }

        if (board.is_full())
        {
            return 0;
        }

        bool maximizing = current_mark == bot_mark;
        int best_score = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();

        for (CellIndex cell : PREFERRED_MOVE_ORDER)
        {
            if (!board.is_cell_empty(cell))
            {
                continue;
            }

            Board next_board = board;
            std::ignore = next_board.place_mark(cell, current_mark);
            int score = minimax(next_board, opposite_mark(current_mark), bot_mark, depth + 1, alpha, beta);

            if (maximizing)
            {
                best_score = std::max(best_score, score);
                alpha = std::max(alpha, best_score);
            }
            else
            {
                best_score = std::min(best_score, score);
                beta = std::min(beta, best_score);
            }

            if (beta <= alpha)
            {
                break;
            }
        }

        return best_score;
    }
};

class MiddleBotStrategy final : public IBotStrategy
{
public:
    explicit MiddleBotStrategy(std::mt19937& random_engine)
        : _random_engine(random_engine), _easy_strategy(random_engine)
    {
    }

    CellIndex choose_move(const Board& board, Mark bot_mark) override
    {
        if (_use_hard_strategy(_random_engine))
        {
            return _hard_strategy.choose_move(board, bot_mark);
        }

        return _easy_strategy.choose_move(board, bot_mark);
    }

private:
    std::mt19937& _random_engine;
    EasyBotStrategy _easy_strategy;
    HardBotStrategy _hard_strategy;
    std::bernoulli_distribution _use_hard_strategy{0.5};
};

enum class BotDifficulty
{
    EASY = 1,
    MIDDLE = 2,
    HARD = 3
};

std::string_view bot_name(BotDifficulty difficulty) noexcept
{
    switch (difficulty)
    {
        case BotDifficulty::EASY:
            return "bot_easy";
        case BotDifficulty::MIDDLE:
            return "bot_middle";
        case BotDifficulty::HARD:
            return "bot_hard";
    }

    return "bot_unknown";
}

std::unique_ptr<IBotStrategy> make_bot_strategy(BotDifficulty difficulty, std::mt19937& random_engine)
{
    switch (difficulty)
    {
        case BotDifficulty::EASY:
            return std::make_unique<EasyBotStrategy>(random_engine);
        case BotDifficulty::MIDDLE:
            return std::make_unique<MiddleBotStrategy>(random_engine);
        case BotDifficulty::HARD:
            return std::make_unique<HardBotStrategy>();
    }

    throw std::invalid_argument("Unknown bot difficulty");
}

class BotPlayer final : public IPlayer
{
public:
    BotPlayer(std::string name, Mark mark, std::unique_ptr<IBotStrategy> strategy)
        : IPlayer(std::move(name), mark), _strategy(std::move(strategy))
    {
        if (!_strategy)
        {
            throw std::invalid_argument("Bot strategy must not be null");
        }
    }

    std::optional<CellIndex> choose_move(const Board& board) override
    {
        return _strategy->choose_move(board, mark());
    }

private:
    std::unique_ptr<IBotStrategy> _strategy;
};

struct CompletedGame final
{
    GameResult result;
    Board finalBoard;
};

class Game final
{
public:
    Game(IPlayer& cross_player, IPlayer& nought_player) : _cross_player(cross_player), _nought_player(nought_player)
    {
        if (_cross_player.mark() != Mark::CROSS || _nought_player.mark() != Mark::NOUGHT)
        {
            throw std::invalid_argument("Game requires one Cross player and one Nought player");
        }
    }

    std::optional<CompletedGame> play()
    {
        Board board;
        IPlayer* current_player = &_cross_player;

        while (true)
        {
            clear_console();
            print_game_header();
            board.print(std::cout);
            std::cout << '\n';

            auto cell = current_player->choose_move(board);
            if (!cell.has_value())
            {
                return std::nullopt;
            }

            if (!board.place_mark(*cell, current_player->mark()))
            {
                throw std::logic_error("Player returned an invalid move");
            }

            if (auto winning_mark = board.winner(); winning_mark.has_value())
            {
                return CompletedGame{*winning_mark == Mark::CROSS ? GameResult::CROSS_WON : GameResult::NOUGHT_WON,
                                     board};
            }

            if (board.is_full())
            {
                return CompletedGame{GameResult::DRAW, board};
            }

            current_player = (current_player == &_cross_player) ? &_nought_player : &_cross_player;
        }
    }

    static void print_game_header()
    {
        std::cout << "TIC-TAC-TOE\n\n";
    }

private:
    IPlayer& _cross_player;
    IPlayer& _nought_player;
};

struct ScoreEntry final
{
    std::string name;
    std::size_t wins = 0;
    std::size_t losses = 0;
};

class Scoreboard final
{
public:
    Scoreboard(std::string first_player_name, std::string second_player_name)
        : _first{std::move(first_player_name)}, _second{std::move(second_player_name)}
    {
    }

    void record(const IPlayer& cross_player, const IPlayer& nought_player, GameResult result)
    {
        switch (result)
        {
            case GameResult::CROSS_WON:
                _record_win(cross_player, nought_player);
                break;
            case GameResult::NOUGHT_WON:
                _record_win(nought_player, cross_player);
                break;
            case GameResult::DRAW:
                ++_draws;
                break;
        }
    }

    void print(std::ostream& output) const
    {
        constexpr std::string_view NAME_HEADER = "player_name";
        constexpr std::string_view WINS_HEADER = "wins";
        constexpr std::string_view LOSSES_HEADER = "losses";

        std::size_t name_width = std::max({NAME_HEADER.size(), _first.name.size(), _second.name.size()});
        constexpr std::size_t WINS_WIDTH = WINS_HEADER.size();
        constexpr std::size_t LOSSES_WIDTH = LOSSES_HEADER.size();

        auto print_separator = [&]
        {
            output << '+' << std::string(name_width + 2, '-') << '+' << std::string(WINS_WIDTH + 2, '-') << '+'
                   << std::string(LOSSES_WIDTH + 2, '-') << "+\n";
        };

        print_separator();
        output << "| " << std::left << std::setw(static_cast<int>(name_width)) << NAME_HEADER << " | " << std::right
               << std::setw(static_cast<int>(WINS_WIDTH)) << WINS_HEADER << " | "
               << std::setw(static_cast<int>(LOSSES_WIDTH)) << LOSSES_HEADER << " |\n";
        print_separator();
        _print_entry(output, _first, name_width, WINS_WIDTH, LOSSES_WIDTH);
        _print_entry(output, _second, name_width, WINS_WIDTH, LOSSES_WIDTH);
        print_separator();
        output << "Draws: " << _draws << "\n";
    }

private:
    ScoreEntry _first;
    ScoreEntry _second;
    std::size_t _draws{0};

    ScoreEntry& _entry(std::string_view player_name)
    {
        if (_first.name == player_name)
        {
            return _first;
        }

        if (_second.name == player_name)
        {
            return _second;
        }

        throw std::logic_error("Unknown scoreboard player");
    }

    void _record_win(const IPlayer& winner, const IPlayer& loser)
    {
        ++_entry(winner.name()).wins;
        ++_entry(loser.name()).losses;
    }

    static void _print_entry(std::ostream& output, const ScoreEntry& entry, std::size_t name_width,
                             std::size_t wins_width, std::size_t losses_width)
    {
        output << "| " << std::left << std::setw(static_cast<int>(name_width)) << entry.name << " | " << std::right
               << std::setw(static_cast<int>(wins_width)) << entry.wins << " | "
               << std::setw(static_cast<int>(losses_width)) << entry.losses << " |\n";
    }
};

struct MatchRecord final
{
    std::size_t id;
    std::string first_player_name;
    std::string second_player_name;
    std::string winner_name;
};

class MatchHistory final
{
public:
    void add(const IPlayer& first_player, const IPlayer& second_player, GameResult result)
    {
        _records.push_back(MatchRecord{_next_match_id++, first_player.name(), second_player.name(),
                                       _winner_name(first_player, second_player, result)});
    }

    void print(std::ostream& output) const
    {
        if (_records.empty())
        {
            output << "No matches have been played in this session.\n";
            return;
        }

        constexpr std::string_view ID_HEADER = "match_id";
        constexpr std::string_view FIRST_HEADER = "player_name_1";
        constexpr std::string_view SECOND_HEADER = "player_name_2";
        constexpr std::string_view WINNER_HEADER = "winner_name";

        std::size_t id_width = ID_HEADER.size();
        std::size_t first_width = FIRST_HEADER.size();
        std::size_t second_width = SECOND_HEADER.size();
        std::size_t winner_width = WINNER_HEADER.size();

        for (const MatchRecord& record : _records)
        {
            id_width = std::max(id_width, std::to_string(record.id).size());
            first_width = std::max(first_width, record.first_player_name.size());
            second_width = std::max(second_width, record.second_player_name.size());
            winner_width = std::max(winner_width, record.winner_name.size());
        }

        auto print_separator = [&]
        {
            output << '+' << std::string(id_width + 2, '-') << '+' << std::string(first_width + 2, '-') << '+'
                   << std::string(second_width + 2, '-') << '+' << std::string(winner_width + 2, '-') << "+\n";
        };

        print_separator();
        output << "| " << std::left << std::setw(static_cast<int>(id_width)) << ID_HEADER << " | "
               << std::setw(static_cast<int>(first_width)) << FIRST_HEADER << " | "
               << std::setw(static_cast<int>(second_width)) << SECOND_HEADER << " | "
               << std::setw(static_cast<int>(winner_width)) << WINNER_HEADER << " |\n";
        print_separator();

        for (const MatchRecord& record : _records)
        {
            output << "| " << std::right << std::setw(static_cast<int>(id_width)) << record.id << " | " << std::left
                   << std::setw(static_cast<int>(first_width)) << record.first_player_name << " | "
                   << std::setw(static_cast<int>(second_width)) << record.second_player_name << " | "
                   << std::setw(static_cast<int>(winner_width)) << record.winner_name << " |\n";
        }

        print_separator();
    }

private:
    std::vector<MatchRecord> _records;
    std::size_t _next_match_id{1};

    static std::string _winner_name(const IPlayer& first_player, const IPlayer& second_player, GameResult result)
    {
        switch (result)
        {
            case GameResult::CROSS_WON:
                return first_player.name();
            case GameResult::NOUGHT_WON:
                return second_player.name();
            case GameResult::DRAW:
                return "draw";
        }

        throw std::logic_error("Unknown game result");
    }
};

class GameSession final
{
public:
    GameSession(std::unique_ptr<IPlayer> cross_player, std::unique_ptr<IPlayer> nought_player, MatchHistory& history)
        : _cross_player(std::move(cross_player)),
          _nought_player(std::move(nought_player)),
          _history(history),
          _scoreboard(_required_player_name(_cross_player.get()), _required_player_name(_nought_player.get()))
    {
    }

    bool run()
    {
        while (true)
        {
            Game game{*_cross_player, *_nought_player};
            auto completed_game = game.play();
            if (!completed_game.has_value())
            {
                return false;
            }

            _scoreboard.record(*_cross_player, *_nought_player, completed_game->result);
            _history.add(*_cross_player, *_nought_player, completed_game->result);

            while (true)
            {
                auto action = _show_post_game_menu(*completed_game);
                if (!action.has_value())
                {
                    return false;
                }

                if (*action == 1)
                {
                    _swap_players();
                    break;
                }

                if (*action == 2)
                {
                    if (!_show_scoreboard())
                    {
                        return false;
                    }
                    continue;
                }

                if (*action == 3)
                {
                    return true;
                }

                throw std::logic_error("Invalid post-game action");
            }
        }
    }

private:
    std::unique_ptr<IPlayer> _cross_player;
    std::unique_ptr<IPlayer> _nought_player;
    MatchHistory& _history;
    Scoreboard _scoreboard;

    static const std::string& _required_player_name(IPlayer* player)
    {
        if (!player)
        {
            throw std::invalid_argument("Game session player must not be null");
        }

        return player->name();
    }

    void _swap_players()
    {
        std::swap(_cross_player, _nought_player);
        _cross_player->set_mark(Mark::CROSS);
        _nought_player->set_mark(Mark::NOUGHT);
    }

    std::optional<int> _show_post_game_menu(const CompletedGame& completed_game) const
    {
        clear_console();
        _print_completed_game(completed_game);
        return read_integer(
            "\n1. Play again\n"
            "2. Show scoreboard\n"
            "3. Exit to main menu\n\n"
            "Select: ",
            1, 3);
    }

    bool _show_scoreboard() const
    {
        clear_console();
        std::cout << "SCOREBOARD\n\n";
        _scoreboard.print(std::cout);
        std::cout << '\n';
        return read_integer("1. Back\n\nSelect: ", 1, 1).has_value();
    }

    void _print_completed_game(const CompletedGame& completed_game) const
    {
        Game::print_game_header();
        completed_game.finalBoard.print(std::cout);
        std::cout << '\n';

        switch (completed_game.result)
        {
            case GameResult::CROSS_WON:
                std::cout << _cross_player->name() << " won!\n";
                break;
            case GameResult::NOUGHT_WON:
                std::cout << _nought_player->name() << " won!\n";
                break;
            case GameResult::DRAW:
                std::cout << "Draw!\n";
                break;
        }
    }
};

class Application final
{
public:
    int run()
    {
        while (true)
        {
            clear_console();
            _print_main_menu();

            auto choice = read_integer("Select: ", 1, 4);
            if (!choice.has_value())
            {
                return 0;
            }

            switch (*choice)
            {
                case 1:
                    if (!_start_human_game())
                    {
                        return 0;
                    }
                    break;
                case 2:
                    if (!_start_bot_game())
                    {
                        return 0;
                    }
                    break;
                case 3:
                    if (!_show_history())
                    {
                        return 0;
                    }
                    break;
                case 4:
                    clear_console();
                    std::cout << "Goodbye.\n";
                    return 0;
                default:
                    throw std::logic_error("Invalid main-menu choice");
            }
        }
    }

private:
    std::mt19937 _random_engine{std::random_device{}()};
    MatchHistory _history;

    static void _print_main_menu()
    {
        std::cout << "TIC-TAC-TOE\n\n"
                  << "1. Start game with human\n"
                  << "2. Start game with bot\n"
                  << "3. History\n"
                  << "4. Exit\n\n";
    }

    bool _start_human_game()
    {
        clear_console();
        std::cout << "HUMAN VS HUMAN\n\n";

        auto first_name = read_player_name("Player 1 name: ");
        if (!first_name.has_value())
        {
            return false;
        }

        auto second_name = read_player_name("Player 2 name: ", *first_name);
        if (!second_name.has_value())
        {
            return false;
        }

        GameSession session{std::make_unique<HumanPlayer>(*first_name, Mark::CROSS),
                            std::make_unique<HumanPlayer>(*second_name, Mark::NOUGHT), _history};
        return session.run();
    }

    bool _start_bot_game()
    {
        clear_console();
        std::cout << "HUMAN VS BOT\n\n";

        auto player_name = read_player_name("Player name: ");
        if (!player_name.has_value())
        {
            return false;
        }

        std::cout << "\nSelect bot difficulty:\n"
                  << "1. Easy\n"
                  << "2. Middle\n"
                  << "3. Hard\n"
                  << "4. Back\n\n";

        auto difficulty_choice = read_integer("Select: ", 1, 4);
        if (!difficulty_choice.has_value())
        {
            return false;
        }

        if (*difficulty_choice == 4)
        {
            return true;
        }

        auto difficulty = static_cast<BotDifficulty>(*difficulty_choice);
        GameSession session{std::make_unique<HumanPlayer>(*player_name, Mark::CROSS),
                            std::make_unique<BotPlayer>(std::string{bot_name(difficulty)}, Mark::NOUGHT,
                                                        make_bot_strategy(difficulty, _random_engine)),
                            _history};
        return session.run();
    }

    bool _show_history()
    {
        clear_console();
        std::cout << "SESSION HISTORY\n\n";
        _history.print(std::cout);
        std::cout << '\n';

        return read_integer("1. Back\n\nSelect: ", 1, 1).has_value();
    }
};

}  // namespace tic_tac_toe

int main()
{
    try
    {
        tic_tac_toe::Application application;
        return application.run();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 1;
    }
}
