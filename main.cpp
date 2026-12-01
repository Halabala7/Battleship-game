#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace std;

const int BOARD_SIZE = 9;
const int SHIP_SIZES[] = {4, 3, 2, 1};

struct InputClosed {};

namespace Color
{
    const char* const RESET = "0";
    const char* const BOLD = "1";
    const char* const DIM = "2";
    const char* const RED = "1;31";
    const char* const GREEN = "32";
    const char* const YELLOW = "33";
    const char* const BLUE = "34";
    const char* const MAGENTA = "35";
    const char* const CYAN = "36";
}

bool colorsEnabled = false;

string colorize(const string& text, const char* code)
{
    if(!colorsEnabled)
    {
        return text;
    }
    return string("\033[") + code + "m" + text + "\033[" + Color::RESET + "m";
}

bool hasEnvironmentVariable(const char* name)
{
#ifdef _MSC_VER
    char* value = nullptr;
    size_t length = 0;
    bool found = _dupenv_s(&value, &length, name) == 0 && value != nullptr;
    free(value);
    return found;
#else
    return getenv(name) != nullptr;
#endif
}

bool enableTerminalColors()
{
#ifdef _WIN32
    if(!_isatty(_fileno(stdout)))
    {
        return false;
    }
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if(output == INVALID_HANDLE_VALUE || !GetConsoleMode(output, &mode))
    {
        return false;
    }
    return SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
#else
    return isatty(fileno(stdout)) != 0;
#endif
}

bool hasFlag(int argc, char** argv, const string& flag)
{
    for(int i = 1; i < argc; i++)
    {
        if(argv[i] == flag)
        {
            return true;
        }
    }
    return false;
}

bool detectColorSupport(int argc, char** argv)
{
    if(hasFlag(argc, argv, "--no-color") || hasEnvironmentVariable("NO_COLOR"))
    {
        return false;
    }
    bool terminalSupportsColors = enableTerminalColors();
    return terminalSupportsColors || hasFlag(argc, argv, "--color");
}

string readLine()
{
    string line;
    if(!getline(cin, line))
    {
        throw InputClosed();
    }
    size_t first = line.find_first_not_of(" \t\r");
    if(first == string::npos)
    {
        return "";
    }
    size_t last = line.find_last_not_of(" \t\r");
    return line.substr(first, last - first + 1);
}

int readChoice(int minValue, int maxValue)
{
    while(true)
    {
        string input = readLine();
        bool isNumber = !input.empty() && input.size() <= 3;
        for(char c : input)
        {
            if(!isdigit(static_cast<unsigned char>(c)))
            {
                isNumber = false;
            }
        }
        if(isNumber)
        {
            int value = stoi(input);
            if(value >= minValue && value <= maxValue)
            {
                return value;
            }
        }
        cout<<"podaj liczbe od "<<minValue<<" do "<<maxValue<<": ";
    }
}

bool readYesNo()
{
    while(true)
    {
        string input = readLine();
        if(input == "t" || input == "T")
        {
            return true;
        }
        if(input == "n" || input == "N")
        {
            return false;
        }
        cout<<"musisz podac t lub n: ";
    }
}

enum class MoveOutcome
{
    Played,
    SaveRequested
};

const string SAVE_COMMAND = "zapisz";
const string SAVE_HEADER = "STATKI_SAVE 1";

enum class AttackResult
{
    Miss,
    Hit,
    Sunk,
    AlreadyAttacked
};

class Ship
{
    private:
        int size;
        int position[2];
        bool isVertical;
        vector<bool> hits;
    public:
        Ship(int x, int y, bool isVertical, int size);
        bool getIsVertical() const;
        int getPositionX() const;
        int getPositionY() const;
        int getSizeOfShip() const;
        bool registerHit(int x, int y);
        bool isSunk() const;
        string hitMask() const;
        bool restoreHits(const string& mask);
};

class Board
{
    private:
        char map[BOARD_SIZE + 1][BOARD_SIZE + 1];
        vector<Ship> ships;
    public:
        Board();
        void printMap(bool showShips) const;
        bool checkShipPlace(int x, int y, bool isVertical, int size) const;
        void addShipToBoard(const Ship& ship);
        bool isAttacked(int row, int col) const;
        bool isUnresolvedHit(int row, int col) const;
        bool isNextToSunkShip(int row, int col) const;
        AttackResult receiveAttack(int row, int col);
        bool areAllShipsSunk() const;
        void save(ostream& out) const;
        bool load(istream& in);
};

class Player
{
    public:
        string name;
        explicit Player(const string& name);
        virtual ~Player() = default;
        void autoShipPlacement(Board& board);
        void manualShipPlacement(Board& board);
        virtual MoveOutcome makeMove(Board& enemyBoard) = 0;
        virtual bool isHuman() const = 0;
        static bool parseCoordinate(const string& position, int& row, int& col);
        static string formatCoordinate(int row, int col);
};

class Human : public Player
{
    public:
        explicit Human(const string& name);
        MoveOutcome makeMove(Board& enemyBoard) override;
        bool isHuman() const override { return true; }
};

class Si : public Player
{
    private:
        bool smart;
        vector<pair<int, int>> findTargetCandidates(const Board& enemyBoard) const;
        vector<pair<int, int>> findHuntCandidates(const Board& enemyBoard) const;
    public:
        explicit Si(bool smart);
        bool isSmart() const { return smart; }
        MoveOutcome makeMove(Board& enemyBoard) override;
        bool isHuman() const override { return false; }
};

class Game
{
    private:
        unique_ptr<Player> players[2];
        Board boards[2];
        int currentPlayer = 0;
        bool hotSeat = false;
        void setupVsSi();
        void setupVsHuman();
        bool chooseShipPlacement();
        void placeShips(int index);
        MoveOutcome playHotSeatTurn();
        MoveOutcome playSingleTurn();
        void printSummary() const;
        bool saveToFile(const string& path) const;
    public:
        void setup(int gamemode);
        bool loadFromFile(const string& path);
        void play(const string& savePath);
};

void printAttackResult(AttackResult result)
{
    switch(result)
    {
        case AttackResult::Miss:
            cout<<colorize("Pudlo!", Color::CYAN)<<"\n";
            break;
        case AttackResult::Hit:
            cout<<colorize("Trafiony!", Color::RED)<<"\n";
            break;
        case AttackResult::Sunk:
            cout<<colorize("Trafiony, zatopiony!", Color::MAGENTA)<<"\n";
            break;
        case AttackResult::AlreadyAttacked:
            cout<<colorize("Pozycja juz byla podana!", Color::YELLOW)<<"\n";
            break;
    }
}

void clearScreen()
{
    if(colorsEnabled)
    {
        cout<<"\033[2J\033[H";
    }
    else
    {
        cout<<string(60, '\n');
    }
}

void waitForEnter(const string& message)
{
    cout<<message;
    readLine();
}

void Game::setup(int gamemode)
{
    if(gamemode == 1)
    {
        setupVsSi();
    }
    else
    {
        setupVsHuman();
    }
}

void Game::setupVsSi()
{
    cout<<"grasz z SI\n";
    cout<<"wybierz poziom trudnosci: [1] latwy (losowe strzaly), [2] trudny: ";
    bool smart = readChoice(1, 2) == 2;
    players[0] = make_unique<Human>("Gracz");
    players[1] = make_unique<Si>(smart);

    placeShips(0);
    cout<<"plansza gracza: \n";
    boards[0].printMap(true);
    cout<<endl;

    players[1]->autoShipPlacement(boards[1]);
    cout<<"statki SI postawione pomyslnie!\n";
}

void Game::setupVsHuman()
{
    hotSeat = true;
    cout<<"gra dla dwoch graczy na jednym komputerze\n";
    for(int i = 0; i < 2; i++)
    {
        string defaultName = "Gracz " + to_string(i + 1);
        cout<<"podaj imie gracza "<<i + 1<<" (Enter = \""<<defaultName<<"\"): ";
        string name = readLine();
        players[i] = make_unique<Human>(name.empty() ? defaultName : name);
    }

    for(int i = 0; i < 2; i++)
    {
        clearScreen();
        cout<<players[i]->name<<" ustawia statki - przeciwnik nie patrzy!\n";
        placeShips(i);
        cout<<"twoja plansza: \n";
        boards[i].printMap(true);
        waitForEnter("nacisnij Enter, aby ukryc plansze i przekazac komputer...");
    }
}

bool Game::chooseShipPlacement()
{
    cout<<"czy chcesz ustawic samodzielnie statki? [t/n]: ";
    return readYesNo();
}

void Game::placeShips(int index)
{
    if(chooseShipPlacement())
    {
        players[index]->manualShipPlacement(boards[index]);
    }
    else
    {
        players[index]->autoShipPlacement(boards[index]);
    }
}

void Game::play(const string& savePath)
{
    cout<<"(wpisz \""<<SAVE_COMMAND<<"\" zamiast wspolrzednej, aby zapisac gre i wrocic do menu)\n";
    while(true)
    {
        MoveOutcome outcome = hotSeat ? playHotSeatTurn() : playSingleTurn();
        if(outcome == MoveOutcome::SaveRequested)
        {
            if(saveToFile(savePath))
            {
                cout<<colorize("gra zapisana do pliku " + savePath, Color::GREEN)<<"\n";
                return;
            }
            cout<<colorize("nie udalo sie zapisac gry do pliku " + savePath, Color::RED)<<"\n";
            continue;
        }

        if(boards[1 - currentPlayer].areAllShipsSunk())
        {
            break;
        }
        currentPlayer = 1 - currentPlayer;
    }
    printSummary();
}

bool Game::saveToFile(const string& path) const
{
    ofstream file(path);
    if(!file)
    {
        return false;
    }

    const Si* si = dynamic_cast<const Si*>(players[1].get());
    file<<SAVE_HEADER<<"\n";
    file<<"hotseat "<<hotSeat<<"\n";
    file<<"smart "<<(si != nullptr && si->isSmart())<<"\n";
    file<<"current "<<currentPlayer<<"\n";
    for(int i = 0; i < 2; i++)
    {
        file<<players[i]->name<<"\n";
        boards[i].save(file);
    }
    return static_cast<bool>(file);
}

bool Game::loadFromFile(const string& path)
{
    ifstream file(path);
    string header, key;
    bool savedHotSeat = false, smart = false;
    int savedCurrent = 0;
    if(!getline(file, header) || header != SAVE_HEADER)
    {
        return false;
    }
    if(!(file>>key>>savedHotSeat) || key != "hotseat" ||
       !(file>>key>>smart) || key != "smart" ||
       !(file>>key>>savedCurrent) || key != "current" ||
       (savedCurrent != 0 && savedCurrent != 1))
    {
        return false;
    }
    file.ignore(numeric_limits<streamsize>::max(), '\n');

    string names[2];
    Board loadedBoards[2];
    for(int i = 0; i < 2; i++)
    {
        if(!getline(file, names[i]) || names[i].empty() || !loadedBoards[i].load(file))
        {
            return false;
        }
        file.ignore(numeric_limits<streamsize>::max(), '\n');
    }
    if(!savedHotSeat && savedCurrent != 0)
    {
        return false;
    }

    hotSeat = savedHotSeat;
    currentPlayer = savedCurrent;
    players[0] = make_unique<Human>(names[0]);
    if(hotSeat)
    {
        players[1] = make_unique<Human>(names[1]);
    }
    else
    {
        players[1] = make_unique<Si>(smart);
    }
    boards[0] = loadedBoards[0];
    boards[1] = loadedBoards[1];

    cout<<"wczytano gre: "<<players[0]->name<<" vs "<<players[1]->name<<"\n";
    if(!hotSeat)
    {
        cout<<"plansza gracza: \n";
        boards[0].printMap(true);
        cout<<"plansza "<<players[1]->name<<": \n";
        boards[1].printMap(false);
    }
    return true;
}

MoveOutcome Game::playSingleTurn()
{
    int defender = 1 - currentPlayer;
    cout<<"\n"<<players[currentPlayer]->name<<" atakuje:"<<endl;
    if(players[currentPlayer]->makeMove(boards[defender]) == MoveOutcome::SaveRequested)
    {
        return MoveOutcome::SaveRequested;
    }
    cout<<"plansza "<<players[defender]->name<<": "<<endl;
    boards[defender].printMap(players[defender]->isHuman());
    return MoveOutcome::Played;
}

MoveOutcome Game::playHotSeatTurn()
{
    int defender = 1 - currentPlayer;
    clearScreen();
    waitForEnter("tura gracza " + players[currentPlayer]->name + " - nacisnij Enter, gdy bedziesz gotowy...");
    cout<<"\ntwoja plansza: \n";
    boards[currentPlayer].printMap(true);
    cout<<"\nplansza przeciwnika ("<<players[defender]->name<<"): \n";
    boards[defender].printMap(false);

    cout<<"\n"<<players[currentPlayer]->name<<" atakuje:"<<endl;
    if(players[currentPlayer]->makeMove(boards[defender]) == MoveOutcome::SaveRequested)
    {
        return MoveOutcome::SaveRequested;
    }
    boards[defender].printMap(false);

    if(!boards[defender].areAllShipsSunk())
    {
        waitForEnter("nacisnij Enter, aby zakonczyc ture...");
    }
    return MoveOutcome::Played;
}

void Game::printSummary() const
{
    cout<<"\n"<<colorize("koniec gry! wygrywa: " + players[currentPlayer]->name, Color::GREEN)<<endl;
    for(int i = 0; i < 2; i++)
    {
        cout<<"\nplansza "<<players[i]->name<<": "<<endl;
        boards[i].printMap(true);
    }
}

Player::Player(const string& name) : name(name) {}

Human::Human(const string& name) : Player(name) {}

Si::Si(bool smart) : Player(smart ? "SI (trudne)" : "SI (latwe)"), smart(smart) {}

bool Player::parseCoordinate(const string& position, int& row, int& col)
{
    if(position.size() != 2)
    {
        return false;
    }
    char letter = static_cast<char>(toupper(static_cast<unsigned char>(position[0])));
    char digit = position[1];
    if(letter < 'A' || letter >= 'A' + BOARD_SIZE)
    {
        return false;
    }
    if(digit < '1' || digit >= '1' + BOARD_SIZE)
    {
        return false;
    }
    row = letter - 'A' + 1;
    col = digit - '1' + 1;
    return true;
}

string Player::formatCoordinate(int row, int col)
{
    string result;
    result += static_cast<char>('A' + row - 1);
    result += static_cast<char>('1' + col - 1);
    return result;
}

MoveOutcome Human::makeMove(Board& enemyBoard)
{
    while(true)
    {
        cout<<"wybierz pozycje: [A-I][1-9]"<<endl;
        string attackPosition = readLine();
        if(attackPosition == SAVE_COMMAND)
        {
            return MoveOutcome::SaveRequested;
        }

        int row, col;
        if(!parseCoordinate(attackPosition, row, col))
        {
            cout<<"bledna wspolrzedna"<<endl;
            continue;
        }

        AttackResult result = enemyBoard.receiveAttack(row, col);
        printAttackResult(result);
        if(result != AttackResult::AlreadyAttacked)
        {
            return MoveOutcome::Played;
        }
    }
}

vector<pair<int, int>> Si::findTargetCandidates(const Board& enemyBoard) const
{
    vector<pair<int, int>> hits;
    for(int row = 1; row <= BOARD_SIZE; row++)
    {
        for(int col = 1; col <= BOARD_SIZE; col++)
        {
            if(enemyBoard.isUnresolvedHit(row, col))
            {
                hits.push_back({row, col});
            }
        }
    }

    vector<pair<int, int>> neighbours;
    if(hits.size() == 1)
    {
        int row = hits[0].first;
        int col = hits[0].second;
        neighbours = {{row - 1, col}, {row + 1, col}, {row, col - 1}, {row, col + 1}};
    }
    else if(hits.size() > 1)
    {
        bool horizontal = hits[0].first == hits[1].first;
        pair<int, int> first = hits.front();
        pair<int, int> last = hits.back();
        if(horizontal)
        {
            neighbours = {{first.first, first.second - 1}, {last.first, last.second + 1}};
        }
        else
        {
            neighbours = {{first.first - 1, first.second}, {last.first + 1, last.second}};
        }
    }

    vector<pair<int, int>> candidates;
    for(const pair<int, int>& cell : neighbours)
    {
        bool inside = cell.first >= 1 && cell.first <= BOARD_SIZE && cell.second >= 1 && cell.second <= BOARD_SIZE;
        if(inside && !enemyBoard.isAttacked(cell.first, cell.second) && !enemyBoard.isNextToSunkShip(cell.first, cell.second))
        {
            candidates.push_back(cell);
        }
    }
    return candidates;
}

vector<pair<int, int>> Si::findHuntCandidates(const Board& enemyBoard) const
{
    vector<pair<int, int>> allCells;
    vector<pair<int, int>> checkerboardCells;
    for(int row = 1; row <= BOARD_SIZE; row++)
    {
        for(int col = 1; col <= BOARD_SIZE; col++)
        {
            if(enemyBoard.isAttacked(row, col) || (smart && enemyBoard.isNextToSunkShip(row, col)))
            {
                continue;
            }
            allCells.push_back({row, col});
            if((row + col) % 2 == 0)
            {
                checkerboardCells.push_back({row, col});
            }
        }
    }

    if(smart && !checkerboardCells.empty())
    {
        return checkerboardCells;
    }
    return allCells;
}

MoveOutcome Si::makeMove(Board& enemyBoard)
{
    vector<pair<int, int>> candidates;
    if(smart)
    {
        candidates = findTargetCandidates(enemyBoard);
    }
    if(candidates.empty())
    {
        candidates = findHuntCandidates(enemyBoard);
    }

    pair<int, int> target = candidates[rand() % candidates.size()];
    cout<<"SI strzela w "<<formatCoordinate(target.first, target.second)<<endl;
    AttackResult result = enemyBoard.receiveAttack(target.first, target.second);
    printAttackResult(result);
    return MoveOutcome::Played;
}

Ship::Ship(int x, int y, bool isVertical, int size)
    : size(size), position{x, y}, isVertical(isVertical), hits(size, false)
{
}

int Ship::getPositionX() const{return position[0];}

int Ship::getPositionY() const{return position[1];}

bool Ship::getIsVertical() const{return isVertical;}

int Ship::getSizeOfShip() const{return size;}

bool Ship::registerHit(int x, int y)
{
    for(int i = 0; i < size; i++)
    {
        int partX = isVertical ? position[0] : position[0] + i;
        int partY = isVertical ? position[1] + i : position[1];
        if(x == partX && y == partY)
        {
            hits[i] = true;
            return true;
        }
    }
    return false;
}

bool Ship::isSunk() const
{
    for(bool hit : hits)
    {
        if(!hit)
        {
            return false;
        }
    }
    return true;
}

string Ship::hitMask() const
{
    string mask;
    for(bool hit : hits)
    {
        mask += hit ? '1' : '0';
    }
    return mask;
}

bool Ship::restoreHits(const string& mask)
{
    if(mask.size() != hits.size())
    {
        return false;
    }
    for(size_t i = 0; i < mask.size(); i++)
    {
        if(mask[i] != '0' && mask[i] != '1')
        {
            return false;
        }
        hits[i] = mask[i] == '1';
    }
    return true;
}

Board::Board()
{
    map[0][0] = '/';
    for(int i = 1; i <= BOARD_SIZE; i++)
    {
        map[0][i] = static_cast<char>('0' + i);
        map[i][0] = static_cast<char>('A' + i - 1);
        for(int j = 1; j <= BOARD_SIZE; j++)
        {
            map[i][j] = '.';
        }
    }
}

const char* cellColor(int row, int col, char cell)
{
    if(row == 0 || col == 0)
    {
        return Color::BOLD;
    }
    switch(cell)
    {
        case 'o':
            return Color::GREEN;
        case 'x':
            return Color::RED;
        case '#':
            return Color::MAGENTA;
        case '-':
            return Color::BLUE;
        default:
            return Color::DIM;
    }
}

void Board::printMap(bool showShips) const
{
    for(int i = 0; i <= BOARD_SIZE; i++)
    {
        for(int j = 0; j <= BOARD_SIZE; j++)
        {
            char cell = map[i][j];
            if(!showShips && cell == 'o')
            {
                cell = '.';
            }
            cout<<colorize(string(1, cell), cellColor(i, j, cell))<<" ";
        }
        cout<<endl;
    }
}

bool Board::checkShipPlace(int x, int y, bool isVertical, int size) const
{
    int endX = isVertical ? x : x + size - 1;
    int endY = isVertical ? y + size - 1 : y;
    if(x < 1 || y < 1 || endX > BOARD_SIZE || endY > BOARD_SIZE)
    {
        return false;
    }

    for(int row = y - 1; row <= endY + 1; row++)
    {
        for(int col = x - 1; col <= endX + 1; col++)
        {
            if(row < 1 || row > BOARD_SIZE || col < 1 || col > BOARD_SIZE)
            {
                continue;
            }
            if(map[row][col] == 'o')
            {
                return false;
            }
        }
    }
    return true;
}

void Board::addShipToBoard(const Ship& ship)
{
    ships.push_back(ship);
    for(int i = 0; i < ship.getSizeOfShip(); i++)
    {
        if(ship.getIsVertical())
        {
            map[ship.getPositionY() + i][ship.getPositionX()] = 'o';
        }
        else
        {
            map[ship.getPositionY()][ship.getPositionX() + i] = 'o';
        }
    }
}

bool Board::isAttacked(int row, int col) const
{
    char cell = map[row][col];
    return cell == 'x' || cell == '-' || cell == '#';
}

bool Board::isUnresolvedHit(int row, int col) const
{
    return map[row][col] == 'x';
}

bool Board::isNextToSunkShip(int row, int col) const
{
    for(int r = max(1, row - 1); r <= min(BOARD_SIZE, row + 1); r++)
    {
        for(int c = max(1, col - 1); c <= min(BOARD_SIZE, col + 1); c++)
        {
            if(map[r][c] == '#')
            {
                return true;
            }
        }
    }
    return false;
}

AttackResult Board::receiveAttack(int row, int col)
{
    if(isAttacked(row, col))
    {
        return AttackResult::AlreadyAttacked;
    }

    for(Ship& ship : ships)
    {
        if(ship.registerHit(col, row))
        {
            map[row][col] = 'x';
            if(!ship.isSunk())
            {
                return AttackResult::Hit;
            }
            for(int i = 0; i < ship.getSizeOfShip(); i++)
            {
                int partX = ship.getIsVertical() ? ship.getPositionX() : ship.getPositionX() + i;
                int partY = ship.getIsVertical() ? ship.getPositionY() + i : ship.getPositionY();
                map[partY][partX] = '#';
            }
            return AttackResult::Sunk;
        }
    }

    map[row][col] = '-';
    return AttackResult::Miss;
}

bool Board::areAllShipsSunk() const
{
    for(const Ship& ship : ships)
    {
        if(!ship.isSunk())
        {
            return false;
        }
    }
    return true;
}

void Board::save(ostream& out) const
{
    for(int row = 1; row <= BOARD_SIZE; row++)
    {
        out<<string(&map[row][1], BOARD_SIZE)<<"\n";
    }
    out<<ships.size()<<"\n";
    for(const Ship& ship : ships)
    {
        out<<ship.getPositionX()<<" "<<ship.getPositionY()<<" "<<ship.getIsVertical()<<" "
           <<ship.getSizeOfShip()<<" "<<ship.hitMask()<<"\n";
    }
}

bool Board::load(istream& in)
{
    const string allowedCells = ".ox#-";
    for(int row = 1; row <= BOARD_SIZE; row++)
    {
        string line;
        if(!(in>>line) || line.size() != BOARD_SIZE)
        {
            return false;
        }
        for(int col = 1; col <= BOARD_SIZE; col++)
        {
            if(allowedCells.find(line[col - 1]) == string::npos)
            {
                return false;
            }
            map[row][col] = line[col - 1];
        }
    }

    size_t shipCount;
    if(!(in>>shipCount) || shipCount != size(SHIP_SIZES))
    {
        return false;
    }
    ships.clear();
    for(size_t i = 0; i < shipCount; i++)
    {
        int x, y, size;
        bool isVertical;
        string mask;
        if(!(in>>x>>y>>isVertical>>size>>mask) || size < 1 || size > BOARD_SIZE)
        {
            return false;
        }
        int endX = isVertical ? x : x + size - 1;
        int endY = isVertical ? y + size - 1 : y;
        if(x < 1 || y < 1 || endX > BOARD_SIZE || endY > BOARD_SIZE)
        {
            return false;
        }
        Ship ship(x, y, isVertical, size);
        if(!ship.restoreHits(mask))
        {
            return false;
        }
        ships.push_back(ship);
    }
    return true;
}

void Player::autoShipPlacement(Board& board)
{
    cout<<"automatyczne wstawianie statkow\n";
    for(int size : SHIP_SIZES)
    {
        int x, y;
        bool isVertical;
        do
        {
            isVertical = rand() % 2 == 0;
            x = rand() % BOARD_SIZE + 1;
            y = rand() % BOARD_SIZE + 1;
        } while(!board.checkShipPlace(x, y, isVertical, size));
        board.addShipToBoard(Ship(x, y, isVertical, size));
    }
}

void Player::manualShipPlacement(Board& board)
{
    cout<<"\nreczne wstawianie statkow\n";
    cout<<"podaj pole poczatkowe statku, a nastepnie kierunek:\n";
    cout<<"statek poziomy rozciaga sie w prawo, pionowy w dol\n";
    for(int size : SHIP_SIZES)
    {
        while(true)
        {
            cout<<"\n";
            board.printMap(true);
            cout<<"statek "<<size<<"-polowy, pole poczatkowe [A-I][1-9]: ";
            int row, col;
            if(!parseCoordinate(readLine(), row, col))
            {
                cout<<"bledna wspolrzedna\n";
                continue;
            }

            bool isVertical = false;
            if(size > 1)
            {
                cout<<"kierunek: [1] poziomo, [2] pionowo: ";
                isVertical = readChoice(1, 2) == 2;
            }

            if(!board.checkShipPlace(col, row, isVertical, size))
            {
                cout<<"statek wychodzi poza plansze lub styka sie z innym statkiem\n";
                continue;
            }
            board.addShipToBoard(Ship(col, row, isVertical, size));
            break;
        }
    }
    cout<<"\nwszystkie statki ustawione!\n";
}

string readOption(int argc, char** argv, const string& option, const string& defaultValue)
{
    for(int i = 1; i + 1 < argc; i++)
    {
        if(argv[i] == option)
        {
            return argv[i + 1];
        }
    }
    return defaultValue;
}

unsigned int readSeed(int argc, char** argv)
{
    string seed = readOption(argc, argv, "--seed", "");
    if(seed.empty())
    {
        return static_cast<unsigned int>(time(nullptr));
    }
    return static_cast<unsigned int>(strtoul(seed.c_str(), nullptr, 10));
}

int selectGameMode()
{
    cout<<"\n========== STATKI ==========\n";
    cout<<"[1] graj przeciwko SI\n";
    cout<<"[2] gra dla dwoch graczy\n";
    cout<<"[3] wczytaj zapisana gre\n";
    cout<<"[0] wyjscie\n";
    cout<<"============================\n";
    cout<<"wybierz opcje: ";
    return readChoice(0, 3);
}

int main(int argc, char** argv)
{
    srand(readSeed(argc, argv));
    colorsEnabled = detectColorSupport(argc, argv);
    const string savePath = readOption(argc, argv, "--save-file", "statki_save.txt");

    cout<<colorize("witamy w grze w statki!", Color::BOLD)<<"\n";

    try
    {
        int gameMode;
        while((gameMode = selectGameMode()) != 0)
        {
            Game game;
            if(gameMode == 3)
            {
                if(!game.loadFromFile(savePath))
                {
                    cout<<colorize("nie udalo sie wczytac zapisu z pliku " + savePath, Color::RED)<<"\n";
                    continue;
                }
            }
            else
            {
                game.setup(gameMode);
            }
            game.play(savePath);
        }
        cout<<"do zobaczenia!\n";
    }
    catch(const InputClosed&)
    {
        cout<<"\nkoniec danych wejsciowych - zamykanie gry\n";
    }

    return 0;
}
