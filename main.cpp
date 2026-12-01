#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <limits>

using namespace std;
class Game;
class Ship;
class Board;
class Player;
class Human;
class Si;

class Game
{
    private:
        void startGameVsSi();
        void startGameVsHuman();
        bool chooseShipPlacement();

    public:
        Player* player1;
        Player* player2;

        Game(int gamemode);
        ~Game();
};
class Board
{
    private:
        char map[10][10];
        vector<Ship> ships;
        void printShips();
        friend class Si;
    public:
        Board();
        void printMap(bool showShips);
        bool autoPlaceShip(int size);
        bool checkShipPlace(int randomX, int randomY, int isVertical, int size);
        void addShipToBoard(const Ship& ship);
        bool receiveAttack(int x, int y);
        bool areAllShipsSunk() const;
};

class Player
{
    public:
        string name;
        bool manualShipPlacement(Board& board);
        bool autoShipPlacement(Board& board);
        virtual bool makeMove(Board& enemyBoard)=0;
        bool isValidCoordinate(const string& position);
};
class Human : public Player
{
    bool makeMove(Board& enemyBoard) override;
};
class Si : public Player
{
    bool makeMove(Board& enemyBoard) override;
};
class Ship
{
    private:
        int size;
        int position[2];
        int isVertical;
    	vector<bool> hits;
	public:
		void setPositionX(int x);
        void setPositionY(int y);
        bool getIsVertical() const;
        int getPositionX() const;
        int getPositionY() const;
        int getSizeOfShip() const;
        Ship(Board& board, int size);

        bool isHitted(int x, int y);
        bool isSunk() const;
};
Game::Game(int gamemode)
{
    if(gamemode == 1)
    {
        player1 = new Human();
        player2 = new Si();
        startGameVsSi();
    }
    else if(gamemode == 2)
    {
        player1 = new Human();
        player2 = new Human();
    }
}
Game::~Game()
{
    delete player1;
    delete player2;
}
void Game::startGameVsSi()
{
    cout<<"grasz z SI\n";
	Board humanBoard;

    if(chooseShipPlacement())
    {
        cout<<"w trakcie tworzenia"<<endl;
    }
    else
    {
        player1->autoShipPlacement(humanBoard);
        cout<<"plansza gracza: \n";
        humanBoard.printMap(true);

        cout<<endl;
    }
    Board siBoard;
    player2->autoShipPlacement(siBoard);
    cout<<"statki si postawione pomyslnie!\n";

  	while(true)
  	{
  		cout<<"gracz atakuje:"<<endl;
    	if(player1->makeMove(siBoard))
    	{
    		cout<<"trafiony!"<<endl;
    		if(siBoard.areAllShipsSunk())
			{
				break;
			}
		}
		cout<<"plansza SI: "<<endl;
		siBoard.printMap(false);
		cout<<"SI atakuje:"<<endl;
		system("pause");
		if(player2->makeMove(humanBoard))
    	{
    		cout<<"trafiony!"<<endl;
    		if(siBoard.areAllShipsSunk())
			{
				break;
			}
		}
		cout<<"plansza gracza: "<<endl;
		humanBoard.printMap(true);
	}
	system("cls");
	cout<<"koniec gry!"<<endl;
	cout<<"plansze: "<<endl;
	cout<<endl;
	cout<<"plansza gracza: "<<endl;
	humanBoard.printMap(true);
	cout<<endl;
	cout<<"plansza komputera: "<<endl;
	siBoard.printMap(false);

	delete player1;
	delete player2;
}
void Game::startGameVsHuman()
{
    cout<<"Opcja w trakcie tworzenia"<<endl;
    system("cls");
}
bool Game::chooseShipPlacement()
{
	return false;
}
bool Human::makeMove(Board& enemyBoard)
{
	string atackPosition = "";

	while(true)
	{
		cout<<"wybierz pozycje: [A-I][1-9]"<<endl;
		cin>>atackPosition;
		atackPosition[0] = toupper(atackPosition[0]);
		if(isValidCoordinate(atackPosition))
		{
			if(enemyBoard.receiveAttack(atackPosition[0], atackPosition[1]))
			{
				return true;
			}
			else
			{
				return false;
			}
		}
		else
		{
			cout<<"bledna wspolrzedna"<<endl;
		}
	}

    return false;
}
bool Player::isValidCoordinate(const string& position)
{
	if(position.size() == 2)
		{
			for(int i=0;i<9;i++)
			{
				char letter = i + 'A';
				if(position[0] == letter)
				{
					if(isdigit(position[1]))
					{
						return true;
					}
				}
			}
		}
	return false;
}
bool Si::makeMove(Board& enemyBoard)
{
    string attackPosition = "";

    while (true)
    {
        char xChar = 'A' + rand() % 9;
        char yChar = '1' + rand() % 9;

        attackPosition = "";
        attackPosition += xChar;
        attackPosition += yChar;

        if (isValidCoordinate(attackPosition))
        {
           if(enemyBoard.receiveAttack(xChar, yChar))
			{
				return true;
			}
			else
			{
				return false;
			}
        }
        else
		{
			cout<<"bledna wspolrzedna"<<endl;
		}
    }

    return false;
}
Ship::Ship(Board& board, int size) :hits(size, false)
{
    this -> size = size;
    int randomX, randomY;

        isVertical = (rand() %2)==0;

        do
        {
            randomX = rand() %9 + 1;
            if(randomX + size > 9 && size>1)
            {
                randomX = randomX - size;
            }
            randomY = rand() %9 + 1;
            if(randomY + size > 9 && size>1)
            {
                randomY = randomY - size;
            }
            }while(!board.checkShipPlace(randomX,randomY,isVertical, size));
            position[0] = randomX;
            position[1] = randomY;
            board.addShipToBoard(*this);
}

void Ship::setPositionX(int x){position[0] = x;}

void Ship::setPositionY(int y){position[1] = y;}

int Ship::getPositionX() const{return position[0];}

int Ship::getPositionY()const{return position[1];}

bool Ship::getIsVertical()const{return isVertical;}

int Ship::getSizeOfShip() const{return size;}

bool Ship::isHitted(int x, int y)
{
	for(int i=0;i<getSizeOfShip();i++)
	{
		if(getIsVertical())
	    {
	        if(x == getPositionX() && y == getPositionY() + i)
	        {
	        	hits[i] = true;
	            return true;
			}
	    }
    	else
		{
	        if(x == getPositionX() + i && y == getPositionY())
	        {
	        	hits[i] = true;
	            return true;
	        }
	    }
	}
	return false;
}
bool Ship::isSunk() const
{
	for(int i=0;i<hits.size();i++)
	{
		if(hits[i] != true)
			return false;
	}
	return true;
}
Board::Board()
{
     map[0][0] = '/';

		for(int i=1; i<10; i++)
		{
			char numbers = i + '0';
			map[0][i] = numbers;
			char letters = i + '@';
			map[i][0] = letters;

			for(int j=1;j<10;j++)
			{
				map[i][j] = '.';
			}
		}
}

void Board::printMap(bool showShips)
{
    for(int i=0; i<10; i++)
	{
		for(int j=0;j<10;j++)
		{
			if(showShips)
			{
				cout<<map[i][j]<<" ";
			}
			else
			{
				if(map[i][j] == 'o')
				{
					cout<<"."<<" ";
				}
				else
				{
					cout<<map[i][j]<<" ";
				}
			}
		}
		cout<<endl;
	}
}

bool Board::checkShipPlace(int randomX, int randomY, int isVertical, int size)
{
   if(isVertical)
    {
        for(int i = -1; i <= 1; i++)
        {
            for(int j = -1; j <= size; j++)
            {
                int checkX = randomX + i;
                int checkY = randomY + j;

                if(map[checkY][checkX] == 'o')
                {
                    return false;
                }
            }
        }
    }
    else
    {
        for(int i = -1; i <= size; i++)
        {
            for(int j = -1; j <= 1; j++)
            {
                int checkX = randomX + i;
                int checkY = randomY + j;

                if(map[checkY][checkX] == 'o')
                {
                    return false;
                }
            }
        }
    }

    return true;
}

void Board::addShipToBoard(const Ship& ship)
{
    ships.push_back(ship);
    if(ship.getIsVertical())
    {
        for(int i=0;i<ship.getSizeOfShip();i++)
        {
            map[ship.getPositionY()+ i][ship.getPositionX()] = 'o';
        }
    }
    else
    {
        for(int i=0;i<ship.getSizeOfShip();i++)
        {
            map[ship.getPositionY()][ship.getPositionX() + i] = 'o';
        }
    }
}

void Board::printShips()
{
    cout<<"wspolrzedne statkow: "<<endl;
    for(size_t i = 0;i<ships.size();i++)
    {
        cout<<ships[i].getSizeOfShip()<<" - polowy: "<<map[ships[i].getPositionY()][0]<<ships[i].getPositionX();
        if(ships[i].getIsVertical())
        {
            cout<<" pionowo"<<endl;
        }
        else
        {
            cout<<" poziomo"<<endl;
        }
    }
    cout<<endl;
}

bool Board::receiveAttack(int x, int y)
{
	x = x - 64;
	y = y - 48;
	if(map[x][y] == 'x' || map[x][y] == '-')
	{
		cout<<"pozycja juz byla podana!"<<endl;
	}
	for (Ship& ship : ships)
	{
        if (ship.isHitted(y, x))
		{
            map[x][y] = 'x';
            if (ship.isSunk())
				{
                	cout << "Zatopiono statek!\n";
            	}
			else
				{
            		cout << "Trafiony!\n";
            	}

            return true;
        }
    }

    map[x][y] = '-';
    cout << "Pudlo!\n";
    return false;
}

bool Board::areAllShipsSunk() const {
    for (const Ship& ship : ships) {
        if (!ship.isSunk()) {
            return false;
        }
    }
    return true;
}

bool Player::autoShipPlacement(Board& board)
{
    cout<<"automatyczne wstawianie statkow\n";

    for(int i=4;i>0;i--)
    {
        Ship s1(board,i);
    }

	return true;
}

bool Player::manualShipPlacement(Board& board)
{
    return false;
}

int main(int argc, char** argv) {
     srand(time(0));

	 cout<<"witamy w grze w statki!\n";

	int gameMode = 1;

	 switch(gameMode)
	 {
	 	case 1:
	 		{
	 		   Game g1(1);
			}
	 		break;
		case 2:
	 		{
	 		    cout<<"w trakcie tworzenia\n";
	 		}
	 		break;
	 	default:
	 		cout<<"nie ma takiej opcji\n";
	 		return 1;
	 }

	return 0;
}
