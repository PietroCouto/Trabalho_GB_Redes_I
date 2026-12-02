/**
 * @author Pietro do Couto Freitas
 */

#ifndef BOARD_H
#define BOARD_H

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <cctype>

/**
 * Handmade Libraries
 */
#include "./ship.hpp"

// Strings for validation
inline constexpr std::string_view lines = "ABCDEFGHIJ";
inline constexpr std::string_view ships = "PA EN CR DE";

class Board
{
public:
    // Constructor
    Board(bool ally_starts, std::string player_name, std::string enemy_name);

    // Methods
    void show_board();
    void show_available_ships();
    void set_game_over();

    int get_available_ships(std::string type);
    int get_ship_size(std::string type);

    std::string enemy_shot(char line, int column);
    std::string get_fleet();

    bool ally_shot(char line, int column, bool hit);
    bool check_game_over();
    bool get_ally_turn();
    bool validate_ally_shot_coordinates(char line, int column);
    bool insert_ship(char line, int column, std::string type, char direction);
    bool insert_enemy_fleet(std::string);

private:
    // Attributes
    int ally_side[10][10];
    int enemy_side[10][10];

    std::string positions;
    std::string player_name;
    std::string enemy_name;

    Ship ships[6];

    bool ally_turn;
    bool game_over;

    // Methods
    bool validate_coordinates(char line, int column);
    bool validate_ship_placement(char line, int column, std::string type, char direction);

    int set_placed(std::string type);
};

/**
 * Constructor
 * @param ally_starts Whether the ally should start the game
 * @param player_name The name of the player
 * @param enemy_name The name of the opponent
 */
Board::Board(bool ally_starts, std::string player_name, std::string enemy_name)
{
    // Set the board to water
    for (int i = 0; i < 10; i++)
    {
        for (int j = 0; j < 10; j++)
        {
            ally_side[i][j] = -1;
            enemy_side[i][j] = -1;
        }
    }

    // Create the ships
    ships[0] = Ship("PA", "Porta-Aviões", 5);
    ships[1] = Ship("EN", "Encouraçado", 4);
    ships[2] = Ship("CR", "Cruzador", 3);
    ships[3] = Ship("CR", "Cruzador", 3);
    ships[4] = Ship("DE", "Destroyer", 2);
    ships[5] = Ship("DE", "Destroyer", 2);

    // Set the starting player
    this->ally_turn = ally_starts;

    this->game_over = false;

    this->player_name = player_name;
    this->enemy_name = enemy_name;
}

/**
 * Displays the game board
 */
void Board::show_board()
{
    std::cout << "              " << player_name;
    std::cout << "                           " << enemy_name << "\n\n";
    std::cout << "   01 02 03 04 05 06 07 08 09 10     01 02 03 04 05 06 07 08 09 10\n\n";

    // Displays the lines
    for (int line = 0; line < lines.size(); line++)
    {
        std::cout << lines.at(line) << "  ";

        // Displays the ally line
        for (int j = 0; j < 10; j++)
        {
            // Display a ship
            if (ally_side[line][j] >= 0 && ally_side[line][j] < 6)
                std::cout << ships[ally_side[line][j]].get_type();

            // Display the water
            if (ally_side[line][j] == -1)
                std::cout << "~~";

            // Display a hit
            if (ally_side[line][j] == 6)
                std::cout << "XX";

            // Display a miss
            if (ally_side[line][j] == 7)
                std::cout << "**";

            std::cout << " ";
        }

        std::cout << " " << lines.at(line) << "  ";

        // Displays the enemy line
        for (int j = 0; j < 10; j++)
        {
            // Display a ship
            if (enemy_side[line][j] >= 0 && enemy_side[line][j] < 6)
                std::cout << ships[enemy_side[line][j]].get_type();

            // Display the water
            if (enemy_side[line][j] == -1)
                std::cout << "~~";

            // Display a hit
            if (enemy_side[line][j] == 6)
                std::cout << "XX";

            // Display a miss
            if (enemy_side[line][j] == 7)
                std::cout << "**";

            std::cout << " ";
        }

        std::cout << " " << lines.at(line) << "\n";
    }

    std::cout << "\n   01 02 03 04 05 06 07 08 09 10     01 02 03 04 05 06 07 08 09 10\n\n";

    std::cout << "~~ - Água\n";
    std::cout << "** - Erro\n";
    std::cout << "XX - Acerto\n\n";
}

/**
 * Checks if a given coordinate is valid
 * @param line The line letter
 * @param column The column number
 * @returns Boolean representing the validity
 */
bool Board::validate_coordinates(char line, int column)
{
    if (column < 1 || column > 10)
        return false;

    if (lines.find(line) == std::string::npos)
        return false;

    return true;
}

/**
 * Validates if it is possible to place a ship
 * @param line The line to insert into
 * @param column The column to insert into
 * @param type The ship's type
 * @param direction The direction of the insertion
 * @returns Boolean representing the validity
 */
bool Board::validate_ship_placement(char line, int column, std::string type, char direction)
{
    // Validate the coordinates
    if (!validate_coordinates(line, column))
        return false;

    int size = get_ship_size(type);

    // Validate the ship's type
    if (size == -1)
        return false;

    // Check if this type is available
    if (get_available_ships(type) == 0)
        return false;

    // Validate horizontally
    if (direction == 'H' || direction == 'h')
    {
        // Check if it is out of bounds
        if (column > (11 - size))
            return false;

        // Validate if the slot is empty
        for (int j = column - 1; j < column + size - 1; j++)
            if (ally_side[lines.find(line)][j] != -1)
                return false;

        return true;
    }

    // Validate vertically
    if (direction == 'V' || direction == 'v')
    {
        // Check if it is out of bounds
        if (lines.substr(lines.size() - (size - 1)).find(line) != std::string::npos)
            return false;

        // Validate if the slot is empty
        for (int i = lines.find(line); i < lines.find(line) + size; i++)
            if (ally_side[i][column - 1] != -1)
                return false;

        return true;
    }

    return false;
}

/**
 * Inserts a ship into the board
 * @param line The line to insert into
 * @param column The column to insert into
 * @param type The ship's type
 * @param direction The direction of the insertion
 * @returns Boolean representing the operation success
 */
bool Board::insert_ship(char line, int column, std::string type, char direction)
{
    line = std::toupper(line);

    // Check if it can be inserted on the given coordinates
    if (!validate_ship_placement(line, column, type, direction))
        return false;

    // Validate the directions
    if (direction != 'H' && direction != 'h' && direction != 'V' && direction != 'v')
        return false;

    int ship_index = set_placed(type);

    // Decrease this type's available ships
    if (ship_index == -1)
        return false;

    // Insert horizontally
    if (direction == 'H' || direction == 'h')
        for (int j = column - 1; j < column + ships[ship_index].get_size() - 1; j++)
            ally_side[lines.find(line)][j] = ship_index;

    // Insert vertically
    if (direction == 'V' || direction == 'v')
        for (int i = lines.find(line); i < lines.find(line) + ships[ship_index].get_size(); i++)
            ally_side[i][column - 1] = ship_index;

    // Save the position
    this->positions.append(type + ":" + std::to_string(std::toupper(line)) + std::to_string(column) + ":" + direction);

    if (get_available_ships("") > 0)
        this->positions.append(" ");

    return true;
}

/**
 * Get a ship's type size
 * @param type The two letter type
 * @returns -1 for invalid type, size for valid
 */
int Board::get_ship_size(std::string type)
{
    int size = -1;

    if (type == "PA")
        size = 5;

    if (type == "EN")
        size = 4;

    if (type == "CR")
        size = 3;

    if (type == "DE")
        size = 2;

    return size;
}

/**
 * Displays which ships are available to place
 */
void Board::show_available_ships()
{
    std::cout << "----- Disponível -----" << "\n";
    std::cout << "PA - Porta-aviões: " << get_available_ships("PA") << "\n";
    std::cout << "EN - Encouraçado: " << get_available_ships("EN") << "\n";
    std::cout << "CR - Cruzador: " << get_available_ships("CR") << "\n";
    std::cout << "DE - Destroyer: " << get_available_ships("DE") << "\n\n";
}

/**
 * Get the amount of available ships
 * @returns The total amount of available ships
 */
int Board::get_available_ships(std::string type)
{
    int available = 0;

    for (int i = 0; i < 6; i++)
        if (!ships[i].is_placed() && (ships[i].get_type().compare(type) == 0 || type.compare("") == 0))
            available++;

    return available;
}

/**
 * Validates an enemy shot
 * @param line The line shot
 * @param column The column shot
 * @returns String with the result
 */
std::string Board::enemy_shot(char line, int column)
{
    // Check if the game has ended
    if (this->game_over)
        return std::string("ERRO jogo acabou!");

    // Check if it is the enemy turn
    if (this->ally_turn)
        return std::string("ERRO turno errado!");

    line = std::toupper(line);

    // Check if the coordinates are valid
    if (!validate_coordinates(line, column))
        return std::string("ERRO Coordenada inválida!");

    // Check if it is a repeated shot
    if (ally_side[lines.find(line)][column - 1] >= 6)
        return std::string("ERRO Coordenada Repetida!");

    this->ally_turn = true;

    // Check if it hit the water
    if (ally_side[lines.find(line)][column - 1] == -1)
    {
        // Set the location as a miss
        ally_side[lines.find(line)][column - 1] = 7;

        return std::string("AGUA");
    }

    // Increment ship's shot count
    ships[ally_side[lines.find(line)][column - 1]].shot();

    // Get the hitten ship
    int ship_index = ally_side[lines.find(line)][column - 1];

    // Register the shot
    ally_side[lines.find(line)][column - 1] = 6;

    // Check if it was a non-sunking hit
    if (!ships[ship_index].has_sunken())
        return std::string("ACERTOU");

    std::string result;

    result.append("AFUNDOU " + ships[ship_index].get_name());

    // Check if the game has ended
    if (check_game_over())
        result.append(" FIM");

    return result;
}

/**
 * Checks if the game has ended
 * @returns boolean indicating the game over
 */
bool Board::check_game_over()
{
    if (this->game_over)
        return true;

    for (int i = 0; i < 6; i++)
        if (!ships[i].has_sunken())
            return false;

    return true;
}

/**
 * Registers a ship from type as placed
 * @param type The type of ship to be registered
 * @returns -1 for error, index of the ship for success
 */
int Board::set_placed(std::string type)
{
    for (int i = 0; i < 6; i++)
    {
        // Check if it is the same type and has not been placed
        if (!ships[i].is_placed() && ships[i].get_type().compare(type) == 0)
        {
            ships[i].place();
            return i;
        }
    }

    return -1;
}

/**
 * Register the ally shot result
 * @param line The line coordinate
 * @param column The column coordinate
 * @param hit If the shot hit a ship
 * @returns Boolean representing the operation success
 */
bool Board::ally_shot(char line, int column, bool hit)
{
    // Check if the game has ended
    if (this->game_over)
        return false;

    // Check if it is the ally turn
    if (!this->ally_turn)
        return false;

    line = std::toupper(line);

    // Validate the coordinates
    if (!validate_coordinates(line, column))
        return false;

    // Check if it is a repeated shot
    if (enemy_side[lines.find(line)][column - 1] >= 6)
        return false;

    enemy_side[lines.find(line)][column - 1] = hit ? 6 : 7;

    this->ally_turn = false;

    return true;
}

/**
 * Get the fleet position
 * @returns String containing the positions
 */
std::string Board::get_fleet()
{
    return "FROTA " + this->positions;
}

/**
 * Get the turn's player
 * @returns bool representing the ally turn
 */
bool Board::get_ally_turn()
{
    return this->ally_turn;
}

/**
 * Check if an ally shot is possible at given coordinates
 * @param line The line coordinate
 * @param column The column coordinate
 * @returns Boolean representing the validity
 */
bool Board::validate_ally_shot_coordinates(char line, int column)
{
    line = std::toupper(line);

    // Validate the coordinates
    if (!validate_coordinates(line, column))
        return false;

    // Check if it is a repeated shot
    if (enemy_side[lines.find(line)][column - 1] >= 6)
        return false;

    return true;
}

/**
 * Set the game as ended
 */
void Board::set_game_over()
{
    this->game_over = true;
}

/**
 * Inserts the enemy fleet
 * @param fleet_str The enemy's fleet string
 * @returns Boolean representing the success
 */
bool Board::insert_enemy_fleet(std::string fleet_str)
{
    // Cópia temporária de enemy_side para validar sem corromper o tabuleiro em caso de erro
    int temp_enemy[10][10];
    for (int r = 0; r < 10; r++)
        for (int c = 0; c < 10; c++)
            temp_enemy[r][c] = enemy_side[r][c];

    // Matriz auxiliar para detectar sobreposição entre os navios recebidos
    bool has_ship[10][10] = {};

    int pa_count = 0;
    int en_count = 0;
    int cr_count = 0;
    int de_count = 0;

    std::stringstream ss(fleet_str);
    std::string entry;

    while (std::getline(ss, entry, ' '))
    {
        if (entry.empty())
            continue;

        size_t first_colon = entry.find(':');
        size_t second_colon = entry.find(':', first_colon == std::string::npos ? 0 : first_colon + 1);
        if (first_colon != 2 || second_colon == std::string::npos || second_colon + 2 != entry.size())
            return false;

        std::string type = entry.substr(0, 2);
        char row_char = std::toupper(static_cast<unsigned char>(entry[first_colon + 1]));
        char orientation = std::toupper(static_cast<unsigned char>(entry[second_colon + 1]));

        if (row_char < 'A' || row_char > 'J' || (orientation != 'H' && orientation != 'V'))
            return false;

        int col = 0;
        try
        {
            std::string col_str = entry.substr(first_colon + 2, second_colon - (first_colon + 2));
            size_t idx = 0;
            col = std::stoi(col_str, &idx);
            if (idx != col_str.size() || col < 1 || col > 10)
                return false;
        }
        catch (...)
        {
            return false;
        }

        // Mapeia o tipo para o índice correspondente do vetor ships[] (0..5)
        int ship_index = -1;
        int length = 0;

        if (type == "PA")
        {
            ship_index = 0;
            length = 5;
            pa_count++;
        }
        else if (type == "EN")
        {
            ship_index = 1;
            length = 4;
            en_count++;
        }
        else if (type == "CR")
        {
            ship_index = 2 + cr_count;
            length = 3;
            cr_count++;
        }
        else if (type == "DE")
        {
            ship_index = 4 + de_count;
            length = 2;
            de_count++;
        }
        else
        {
            return false;
        }

        int r = row_char - 'A';
        int c = col - 1;

        if (orientation == 'H' && c + length > 10)
            return false;
        if (orientation == 'V' && r + length > 10)
            return false;

        for (int i = 0; i < length; i++)
        {
            int cur_r = (orientation == 'V') ? r + i : r;
            int cur_c = (orientation == 'H') ? c + i : c;

            // Impede sobreposição entre dois navios da frota
            if (has_ship[cur_r][cur_c])
                return false;

            has_ship[cur_r][cur_c] = true;

            // Preenche apenas se a célula ainda for água não explorada (-1), mantendo tiros (6 e 7)
            if (temp_enemy[cur_r][cur_c] == -1)
                temp_enemy[cur_r][cur_c] = ship_index;
        }
    }

    if (pa_count != 1 || en_count != 1 || cr_count != 2 || de_count != 2)
        return false;

    // Aplica o resultado validado no tabuleiro do inimigo
    for (int r = 0; r < 10; r++)
        for (int c = 0; c < 10; c++)
            enemy_side[r][c] = temp_enemy[r][c];

    return true;
}

#endif