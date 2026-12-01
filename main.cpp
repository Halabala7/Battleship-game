#include <cctype>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

using namespace std;

const int BOARD_SIZE = 9;
const int SHIP_SIZES[] = {4, 3, 2, 1};

struct InputClosed {};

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
        AttackResult receiveAttack(int row, int col);
        bool areAllShipsSunk() const;
};

class Player
{
    public:
        string name;
        explicit Player(const string& name);
        virtual ~Player() = default;
        void autoShipPlacement(Board& board);
        void manualShipPlacement(Board& board);
        virtual bool makeMove(Board& enemyBoard) = 0;
        static bool parseCoordinate(const string& position, int& row, int& col);
        static string formatCoordinate(int row, int col);
};

class Human : public Player
{
    public:
        explicit Human(const string& name);
        bool makeMove(Board& enemyBoard) override;
};

class Si : public Player
{
    public:
        Si();
        bool makeMove(Board& enemyBoard) override;
};

class Game
{
    private:
        unique_ptr<Player> player1;
        unique_ptr<Player> player2;
        void startGameVsSi();
        void startGameVsHuman();
        bool chooseShipPlacement();
        void placeShips(Player& player, Board& board);
    public:
        explicit Game(int gamemode);
};

void printAttackResult(AttackResult result)
{
    switch(result)
    {
        case AttackResult::Miss:
            cout<<"Pudlo!\n";
            break;
        case AttackResult::Hit:
            cout<<"Trafiony!\n";
            break;
        case AttackResult::Sunk:
            cout<<"Trafiony, zatopiony!\n";
            break;
        case AttackResult::AlreadyAttacked:
            cout<<"Pozycja juz byla podana!\n";
            break;
    }
}

Game::Game(int gamemode)
{
    if(gamemode == 1)
    {
        player1 = make_unique<Human>("Gracz");
        player2 = make_unique<Si>();
        startGameVsSi();
    }
    else if(gamemode == 2)
    {
        player1 = make_unique<Human>("Gracz 1");
        player2 = make_unique<Human>("Gracz 2");
        startGameVsHuman();
    }
}

void Game::startGameVsSi()
{
    cout<<"grasz z SI\n";

    Board humanBoard;
    placeShips(*player1, humanBoard);
    cout<<"plansza gracza: \n";
    humanBoard.printMap(true);
    cout<<endl;

    Board siBoard;
    player2->autoShipPlacement(siBoard);
    cout<<"statki SI postawione pomyslnie!\n";

    Player* winner = nullptr;
    while(winner == nullptr)
    {
        cout<<"gracz atakuje:"<<endl;
        player1->makeMove(siBoard);
        cout<<"plansza SI: "<<endl;
        siBoard.printMap(false);
        if(siBoard.areAllShipsSunk())
        {
            winner = player1.get();
            break;
        }

        cout<<"SI atakuje:"<<endl;
        player2->makeMove(humanBoard);
        cout<<"plansza gracza: "<<endl;
        humanBoard.printMap(true);
        if(humanBoard.areAllShipsSunk())
        {
            winner = player2.get();
        }
    }

    cout<<"\nkoniec gry! wygrywa: "<<winner->name<<endl;
    cout<<"\nplansza gracza: "<<endl;
    humanBoard.printMap(true);
    cout<<"\nplansza komputera: "<<endl;
    siBoard.printMap(true);
}

bool Game::chooseShipPlacement()
{
    cout<<"czy chcesz ustawic samodzielnie statki? [t/n]: ";
    return readYesNo();
}

void Game::placeShips(Player& player, Board& board)
{
    if(chooseShipPlacement())
    {
        player.manualShipPlacement(board);
    }
    else
    {
        player.autoShipPlacement(board);
    }
}

void Game::startGameVsHuman()
{
    cout<<"Opcja w trakcie tworzenia"<<endl;
}

Player::Player(const string& name) : name(name) {}

Human::Human(const string& name) : Player(name) {}

Si::Si() : Player("SI") {}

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

bool Human::makeMove(Board& enemyBoard)
{
    while(true)
    {
        cout<<"wybierz pozycje: [A-I][1-9]"<<endl;
        string attackPosition = readLine();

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
            return result != AttackResult::Miss;
        }
    }
}

bool Si::makeMove(Board& enemyBoard)
{
    vector<pair<int, int>> candidates;
    for(int row = 1; row <= BOARD_SIZE; row++)
    {
        for(int col = 1; col <= BOARD_SIZE; col++)
        {
            if(!enemyBoard.isAttacked(row, col))
            {
                candidates.push_back({row, col});
            }
        }
    }

    pair<int, int> target = candidates[rand() % candidates.size()];
    cout<<"SI strzela w "<<formatCoordinate(target.first, target.second)<<endl;
    AttackResult result = enemyBoard.receiveAttack(target.first, target.second);
    printAttackResult(result);
    return result != AttackResult::Miss;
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
            cout<<cell<<" ";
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
    return map[row][col] == 'x' || map[row][col] == '-';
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
            return ship.isSunk() ? AttackResult::Sunk : AttackResult::Hit;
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

unsigned int readSeed(int argc, char** argv)
{
    for(int i = 1; i + 1 < argc; i++)
    {
        if(string(argv[i]) == "--seed")
        {
            return static_cast<unsigned int>(strtoul(argv[i + 1], nullptr, 10));
        }
    }
    return static_cast<unsigned int>(time(nullptr));
}

int selectGameMode()
{
    cout<<"\n========== STATKI ==========\n";
    cout<<"[1] graj przeciwko SI\n";
    cout<<"[2] gra dla dwoch graczy\n";
    cout<<"[0] wyjscie\n";
    cout<<"============================\n";
    cout<<"wybierz opcje: ";
    return readChoice(0, 2);
}

int main(int argc, char** argv)
{
    srand(readSeed(argc, argv));

    cout<<"witamy w grze w statki!\n";

    try
    {
        int gameMode;
        while((gameMode = selectGameMode()) != 0)
        {
            Game game(gameMode);
        }
        cout<<"do zobaczenia!\n";
    }
    catch(const InputClosed&)
    {
        cout<<"\nkoniec danych wejsciowych - zamykanie gry\n";
    }

    return 0;
}
