/**
 * @author Pietro do Couto Freitas
 */

#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <limits>

/**
 * Handmade Libraries
 */
#include "./libs/board.hpp"
#include "./libs/server.hpp"
#include "./libs/utils.hpp"

// Maximum reconnection attempts
#define MAX_ATTEMPTS 15

inline std::thread listen_t;
inline Server *server;
inline Board *board;
/**
 * Prototypes
 */
bool reconnection_handler();
bool ready_handler();
bool greetings_handler(std::string *name, std::string *enemy_name);
bool message_handler(std::string message);
bool ally_play_handler(int *sequence);
bool enemy_play_handler(int *sequence, std::string *last_reply);
void farewell_handler();
bool fleet_exchange_handler();

/**
 * Battleship game
 * @param argc Argument count
 * @param argv Argument array
 * @returns -1 for error, 0 for success
 */
int main(int argc, char *argv[])
{
    int mode = validate_options(argc, argv);

    // Check if the selected mode is valid
    if (mode == -1)
        return show_usage();

    // Create the server
    server = new Server(mode);

    // Client mode
    if (mode == 0)
    {
        std::cout << "Conectando em " << argv[2] << ":" << argv[3] << "...\n";

        if (server->start(std::stoi(argv[3]), argv[2]) == -1)
        {
            wait_for_enter("ERRO ao conectar ao servidor! Encerrando...");
            return -1;
        }
    }

    // Server mode
    if (mode == 1)
    {
        std::cout << "Iniciando servidor e aguardando conexões...\n";

        if (server->start(std::stoi(argv[2])) == -1)
        {
            wait_for_enter("ERRO ao receber conexões! Encerrando...");
            return -1;
        }
    }

    // Start the listening thread
    listen_t = std::thread(&Server::receive_message, server);

    // Strings to hold the players' names
    std::string name;
    std::string enemy_name;

    if (!greetings_handler(&name, &enemy_name))
        return -1;

    std::cout << "Jogando contra: " << enemy_name << "\n";

    // Start the board
    board = new Board(mode);

    // TODO remove after tests
    board->insert_ship('A', 3, "PA", 'H');
    board->insert_ship('B', 1, "DE", 'V');
    board->insert_ship('D', 1, "DE", 'V');
    board->insert_ship('C', 6, "EN", 'V');
    board->insert_ship('I', 4, "CR", 'H');
    board->insert_ship('H', 10, "CR", 'V');

    // Insert the ships into the board
    insert_ships(board);

    if (!ready_handler())
        return -1;

    int sequence = 1;
    int last_received = 0;

    std::string last_reply;
    int attempts = 1;

    // Game loop
    while (!board->check_game_over())
    {
        system("clear");

        // Display the game board
        board->show_board();

        // Ally turn
        if (board->get_ally_turn() && !ally_play_handler(&sequence))
        {
            if (attempts >= 10)
            {
                std::cout << "Excesso de tentativas!\n";

                message_handler("ERRO Excesso de tentativas, encerrando!");

                return -1;
            }

            attempts++;

            continue;
        }

        attempts = 1;

        // Enemy turn
        if (!board->get_ally_turn() && !enemy_play_handler(&sequence, &last_reply))
            return -1;
    }

    // Exchange and validate the fleets
    if (!fleet_exchange_handler())
        return -1;

    // End the communication
    farewell_handler();

    // Set the connection as closed to be able to join the thread
    server->close_connection();

    // Join the thread
    if (listen_t.joinable())
        listen_t.join();

    return 0;
}

/**
 * Handles the reconnection process
 * @returns Boolean representing the success
 */
bool reconnection_handler()
{
    std::cout << "Conexão perdida!\n";

    int i = 1;

    // Try to reconnect
    while (!server->is_connected() && i <= MAX_ATTEMPTS)
    {
        std::cout << "[" << i << "] Reconectando...\n";

        // Check if the listening thread is joinable
        if (listen_t.joinable())
            listen_t.join();

        // Try to reconnect
        if (server->reconnect() == 0)
        {
            listen_t = std::thread(&Server::receive_message, server);

            wait_for_enter("Conexão reestabelecida!");

            return true;
        }

        i++;

        // Put the thread to sleep to give some time between attempts
        std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    }

    std::cout << "Limite de tentativas excedido!\n";

    return false;
}

/**
 * Handles the ready process
 * @returns Boolean representing the success
 */
bool ready_handler()
{
    if (!message_handler("PRONTO"))
    {
        wait_for_enter("ERRO ao enviar mensagem de pronto! Encerrando...");
        return false;
    }

    while (true)
    {
        if (server->has_message() && server->get_message().rfind("PRONTO", 0) == 0)
            return true;

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/**
 * Handles the greeting process
 * @param name String pointer to hold the player's name
 * @param enemy_name String pointer to hold the enemy player's name
 * @returns Boolean representing the success
 */
bool greetings_handler(std::string *name, std::string *enemy_name)
{

    std::cout << "Digite seu nome: ";
    std::cin >> *name;

    if (!message_handler("OLA 1 " + *name))
    {
        wait_for_enter("ERRO ao enviar mensagem de apresentação! Encerrando...");
        return false;
    }

    while (true)
    {
        if (server->has_message())
        {
            std::string message = server->get_message();

            if (message.rfind("OLA", 0) == 0)
            {
                // Check if the protocol version is invalid
                if (message.size() < 7 || (message.at(4) != '1' || message.at(5) != ' '))
                {
                    message_handler("ERRO versão do protocolo incompatível!");
                    wait_for_enter("ERRO versão do protocolo incompatível! Encerrando...");
                    return false;
                }

                *enemy_name = message.substr(6);

                return true;
            }
        }

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/**
 * Send a message to the peer
 * @param message The message to be sent
 * @returns Boolean representing the success
 */
bool message_handler(std::string message)
{
    while (server->send_message(message) == -1)
    {
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }

    return true;
}

/**
 * Performs the ally play
 * @param board Pointer to the game board
 * @param sequence Pointer to the sequence number counter
 * @returns Boolean representing the success of the operation
 */
bool ally_play_handler(int *sequence)
{
    char line = ' ';
    int column = -1;

    std::string message = "TIRO " + std::to_string(*sequence) + " ";

    // Get the coordinates from user
    while (true)
    {

        std::cout << "Linha (A-J): ";

        std::cin >> line;

        std::cout << "Coluna (1-10): ";

        if (!(std::cin >> column))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            wait_for_enter("Coluna inválida!");
            continue;
        }

        if (!board->validate_ally_shot_coordinates(line, column))
        {
            wait_for_enter("Jogada inválida!");
            continue;
        }

        break;
    }

    // Assemble the message
    message += line;
    message += std::to_string(column);

    // Send the message
    if (!message_handler(message))
        return false;

    bool hit = false;

    int result_sequence = 0;

    auto start = std::chrono::steady_clock::now();

    // Wait for the result
    while (true)
    {
        if (server->has_message())
        {
            std::string reply = server->get_message();

            if (reply.rfind("ERRO", 0) == 0)
            {
                std::cout << reply << "\n";
                return false;
            }

            if (reply.rfind("RESULTADO", 0) == 0)
            {
                try
                {
                    result_sequence = std::stoi(reply.substr(10));
                }
                catch (...)
                {
                    message_handler("ERRO número de sequência inválido!");
                    continue;
                }

                if (result_sequence != *sequence)
                    continue;

                if (reply.find("AGUA") == std::string::npos && reply.find("ACERTOU") == std::string::npos && reply.find("AFUNDOU") == std::string::npos)
                {
                    message_handler("ERRO resultado inválido!");
                    continue;
                }

                // Check if the shot hit the water
                if (reply.rfind("AGUA") != std::string::npos)
                    hit = false;

                // Check if a ship has been hit
                if (reply.find("ACERTOU") != std::string::npos)
                    hit = true;

                // Check if a ship has been sunken
                if (reply.find("AFUNDOU") != std::string::npos)
                {
                    std::cout << reply.substr(reply.find("AFUNDOU"));
                    hit = true;
                }

                // Register the result
                board->ally_shot(line, column, hit);

                // Check if the game has ended
                if (reply.find("FIM") != std::string::npos)
                    board->set_game_over();

                (*sequence)++;

                return true;
            }
        }

        if (std::chrono::steady_clock::now() - start >= std::chrono::seconds(5))
        {
            std::cout << "Sem resposta do adversário, reenviando tiro...\n";

            // Send the message
            if (!message_handler(message))
                return false;

            start = std::chrono::steady_clock::now();
        }

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/**
 * Performs the enemy play
 * @param board Pointer to the game board
 * @param sequence Pointer to the sequence number counter
 * @param last_reply Pointer to the last reply string
 * @returns Boolean representing the success of the operation
 */
bool enemy_play_handler(int *sequence, std::string *last_reply)
{
    int shot_sequence = 0;

    // Wait for the enemy
    while (true)
    {
        // Check for messages
        if (server->has_message())
        {
            std::string message = server->get_message();

            int space = message.find_last_of(' ');

            // Check the message formatting
            if (message.rfind("TIRO ", 0) != 0 || space == std::string::npos || space < 6 || space + 2 >= message.size())
            {
                // Send the error
                if (!message_handler("ERRO formato inválido!"))
                    return false;

                continue;
            }

            // Try to extract the sequence number
            try
            {
                std::string sequence_string = message.substr(5, space - 5);
                size_t index = 0;
                shot_sequence = std::stoi(sequence_string, &index);

                if (index != sequence_string.size())
                    throw("");
            }
            catch (...)
            {
                // Send the error
                if (!message_handler("ERRO número de sequência inválido!"))
                    return false;

                continue;
            }

            // Check if it is a repeated sequence number
            if (*sequence > 1 && shot_sequence == *sequence - 1)
            {
                if (!message_handler(*last_reply))
                    return false;

                continue;
            }

            // Check if the sequence number matches the expected one
            if (shot_sequence != *sequence)
                continue;

            // Get the line coordinate
            char line = message.at(space + 1);

            int column = 0;

            // Try to extract the column coordinate
            try
            {
                std::string column_string = message.substr(space + 2);
                size_t index = 0;
                column = std::stoi(column_string, &index);

                if (index != column_string.size())
                    throw("");
            }
            catch (...)
            {
                // Send the error
                if (!message_handler("ERRO coluna inválida!"))
                    return false;

                continue;
            }

            // Assembles the reply
            std::string reply = "RESULTADO " + std::to_string(*sequence) + " ";

            // Perform the play
            std::string result = board->enemy_shot(line, column);

            // Check if an error happened
            if (result.rfind("ERRO", 0) == 0)
            {
                // Send the error
                if (!message_handler(result))
                    return false;

                continue;
            }

            // Append the result to the reply
            reply.append(result);

            // Save the reply for later usage
            *last_reply = reply;

            // Send reply
            if (!message_handler(reply))
                return false;

            // Increment the sequence number
            (*sequence)++;

            return true;
        }

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/**
 * Handles the farewell process
 */
void farewell_handler()
{
    server->send_message("TCHAU");

    auto start = std::chrono::steady_clock::now();

    while (true)
    {
        if (server->has_message() && server->get_message() == "TCHAU")
            break;

        if (!server->is_connected())
            break;

        if (std::chrono::steady_clock::now() - start >= std::chrono::seconds(5))
            break;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
}

/**
 * Send the ally fleet and check the enemy's one
 * @returns The success of the operation
 */
bool fleet_exchange_handler()
{
    // Send the fleet
    if (!message_handler(board->get_fleet()))
        return false;

    int attempts = 1;

    // Wait for the enemy fleet
    while (attempts <= MAX_ATTEMPTS)
    {
        // Check for messages
        if (server->has_message())
        {
            attempts++;

            std::string message = server->get_message();

            // Check for malformed fleet message
            if (message.rfind("FROTA ") != 0 || message.size() <= 6)
            {
                if (!message_handler("ERRO Formato errado da frota!"))
                    return false;

                continue;
            }

            // Validate the enemy fleet
            if (!board->insert_enemy_fleet(message.substr(6)))
                std::cout << "Frota do inimigo é inválida!\n";

            return true;
        }

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return false;
}