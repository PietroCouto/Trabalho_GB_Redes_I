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

#include "./ship.hpp"

inline constexpr std::string_view lines = "ABCDEFGHIJ";
inline constexpr std::string_view ships = "PA EN CR DE";

class Board
{
public:
    // Constructor
    Board(bool ally_starts);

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
 */
Board::Board(bool ally_starts)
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
    ships[0] = Ship("PA", 5);
    ships[1] = Ship("EN", 4);
    ships[2] = Ship("CR", 3);
    ships[3] = Ship("CR", 3);
    ships[4] = Ship("DE", 2);
    ships[5] = Ship("DE", 2);

    // Set the starting player
    this->ally_turn = ally_starts;

    this->game_over = false;
}

/**
 * Displays the game board
 */
void Board::show_board()
{
    std::cout << "              JOGADOR                           INIMIGO\n\n";
    std::cout << "   01 02 03 04 05 06 07 08 09 10     01 02 03 04 05 06 07 08 09 10\n\n";

    // Displays the lines
    for (int line = 0; line < lines.size(); line++)
    {
        std::cout << lines.at(line) << "  ";

        // Displays the ally line
        for (int j = 0; j < 10; j++)
        {
            if (ally_side[line][j] >= 0 && ally_side[line][j] < 6)
                std::cout << ships[ally_side[line][j]].get_type();

            if (ally_side[line][j] == -1)
                std::cout << "~~";

            if (ally_side[line][j] == 6)
                std::cout << "XX";

            if (ally_side[line][j] == 7)
                std::cout << "**";

            std::cout << " ";
        }

        std::cout << " " << lines.at(line) << "  ";

        // Displays the enemy line
        for (int j = 0; j < 10; j++)
        {
            if (enemy_side[line][j] == -1)
                std::cout << "~~";

            if (enemy_side[line][j] == 6)
                std::cout << "XX";

            if (enemy_side[line][j] == 7)
                std::cout << "**";

            std::cout << " ";
        }

        std::cout << " " << lines.at(line) << "\n";
    }

    std::cout << "\n   01 02 03 04 05 06 07 08 09 10     01 02 03 04 05 06 07 08 09 10\n\n";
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
    this->positions.append(type + ":" + line + std::to_string(column) + ":" + direction);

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

    result.append("AFUNDOU " + ships[ship_index].get_type());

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

bool Board::insert_enemy_fleet(std::string fleet_str)
{
    // Temporary 10x10 grid to validate placement without corrupting board state
    char audit_grid[10][10] = {};

    // Expected fleet counts: 1 PA (5), 1 EN (4), 2 CR (3), 2 DE (2)
    int pa_count = 0;
    int en_count = 0;
    int cr_count = 0;
    int de_count = 0;

    std::stringstream ss(fleet_str);
    std::string entry;

    // Split by ' ' (e.g., "PA:A3:H DE:B1:V DE:D1:V EN:C6:V CR:I4:H CR:H10:V")
    while (std::getline(ss, entry, ' '))
    {
        if (entry.empty())
            continue;

        // Expected format: <TYPE>:<ROW><COL>-<ORIENT> (minimum 6 chars, e.g. "PA:A3-H")
        size_t colon = entry.find(':');
        size_t dash = entry.find(':', colon == std::string::npos ? 0 : colon + 1);
        if (colon != 2 || dash == std::string::npos || dash + 2 != entry.size())
            return false;

        std::string type = entry.substr(0, 2);
        char row_char = std::toupper(static_cast<unsigned char>(entry[colon + 1]));
        char orientation = std::toupper(static_cast<unsigned char>(entry[dash + 1]));

        // Validate row (A-J) and orientation (H or V)
        if (row_char < 'A' || row_char > 'J' || (orientation != 'H' && orientation != 'V'))
            return false;

        // Parse column (1-10) strictly
        int col = 0;
        try
        {
            std::string col_str = entry.substr(colon + 2, dash - (colon + 2));
            size_t idx = 0;
            col = std::stoi(col_str, &idx);
            if (idx != col_str.size() || col < 1 || col > 10)
                return false;
        }
        catch (...)
        {
            return false;
        }

        // Determine ship length and enforce exact fleet composition
        int length = 0;
        if (type == "PA")
        {
            length = 5;
            pa_count++;
        }
        else if (type == "EN")
        {
            length = 4;
            en_count++;
        }
        else if (type == "CR")
        {
            length = 3;
            cr_count++;
        }
        else if (type == "DE")
        {
            length = 2;
            de_count++;
        }
        else
        {
            return false;
        }

        int r = row_char - 'A';
        int c = col - 1;

        // Bounds check
        if (orientation == 'H' && c + length > 10)
            return false;
        if (orientation == 'V' && r + length > 10)
            return false;

        // Overlap check and placement on audit grid
        for (int i = 0; i < length; i++)
        {
            int cur_r = (orientation == 'V') ? r + i : r;
            int cur_c = (orientation == 'H') ? c + i : c;

            if (audit_grid[cur_r][cur_c] != '\0')
                return false;

            audit_grid[cur_r][cur_c] = 'S';
        }
    }

    // Verify exact required ship counts (6 ships total: 1 PA, 1 EN, 2 CR, 2 DE)
    if (pa_count != 1 || en_count != 1 || cr_count != 2 || de_count != 2)
        return false;

    // Cross-check the declared fleet against your tracked enemy board hits/misses
    // (Adjust member name `enemy_board` / cell markers to match your board.hpp)
    for (int r = 0; r < 10; r++)
    {
        for (int c = 0; c < 10; c++)
        {
            if (enemy_side[r][c] == 6 && audit_grid[r][c] != 'S')
                return false;

            if (enemy_side[r][c] == 7 && audit_grid[r][c] == 'S')
                return false;
        }
    }

    return true;
}

#endif