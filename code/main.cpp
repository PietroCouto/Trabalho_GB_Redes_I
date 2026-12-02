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

/**
 * Global variables
 */
inline std::thread listen_t;
inline Server *server;
inline Board *board;
inline int sequence = 1;
inline int enemy_sequence = 1;
inline int last_received_sequence = 0;
inline int last_sent_sequence = 0;
inline std::string last_message = "";
inline std::string last_reply = "";
inline bool in_game = false;

/**
 * Prototypes
 */
bool reconnection_handler();
bool ready_handler();
bool greetings_handler(std::string *name, std::string *enemy_name);
bool message_handler(std::string message);
bool ally_play_handler();
bool enemy_play_handler();
void farewell_handler();
bool fleet_exchange_handler();
bool resume_handler();

/**
 * Battleship game
 * @param argc Argument count
 * @param argv Argument array
 * @returns -1 for error, 0 for success
 */
int main(int argc, char *argv[])
{
    // Validate the provided options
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

        // Try to start the client
        if (server->start(std::stoi(argv[3]), argv[2]) == -1)
        {
            std::cout << "ERRO ao conectar ao servidor! Encerrando...\n";
            return -1;
        }
    }

    // Server mode
    if (mode == 1)
    {
        std::cout << "Iniciando servidor e aguardando conexões...\n";

        // Try to start the server
        if (server->start(std::stoi(argv[2])) == -1)
        {
            std::cout << "ERRO ao receber conexões! Encerrando...\n";
            return -1;
        }
    }

    // Start the listening thread
    listen_t = std::thread(&Server::receive_message, server);

    // Strings to hold the players' names
    std::string name;
    std::string enemy_name;

    // Handle the greetings process
    if (!greetings_handler(&name, &enemy_name))
        return -1;

    // Start the board
    board = new Board(mode, name, enemy_name);

    // Insert the ships into the board
    insert_ships(board);

    // Updates the board
    board->show_board();

    // Handle the ready state process
    if (!ready_handler())
        return -1;

    int attempts = 1;

    in_game = true;

    // Game loop
    while (!board->check_game_over())
    {
        // Ally turn
        if (board->get_ally_turn() && !ally_play_handler() && !board->check_game_over())
        {
            // If attempts exceed MAX_ATTEMPTS, something must be broken somewhere
            if (attempts >= MAX_ATTEMPTS)
            {
                // Warn the player that it is killing the game
                std::cout << "Excesso de tentativas! Encerrando...\n";

                // Warn the peer that it is killing the connection
                message_handler("ERRO Excesso de tentativas, encerrando!");

                return -1;
            }

            attempts++;

            continue;
        }

        // Reset ally attempts
        attempts = 1;

        // Enemy's turn
        if (!board->get_ally_turn() && !board->check_game_over())
        {
            // Inform the player that it is waiting for the opponent
            std::cout << "Aguardando jogada de " << enemy_name << "...\n";

            // Check for critical failures
            if (!enemy_play_handler())
                return -1;
        }
    }

    in_game = false;

    // Exchange and validate the fleets
    if (!fleet_exchange_handler())
        return -1;

    system("clear");

    board->show_board();

    // Display the winner
    std::cout << "Vitória de: " << (board->get_ally_turn() ? enemy_name : name) << "\n\n";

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

    // Try to reconnect for MAX_ATTEMPTS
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

            std::cout << "Conexão reestabelecida!\n";

            if (in_game)
                return resume_handler();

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

    std::cout << "Aguardando inimigo...\n\n";

    while (true)
    {
        if (server->has_message())
        {
            std::string message = server->get_message();

            // Check for errors
            if (message.rfind("ERRO ", 0) == 0)
            {
                std::cout << message << '\n';
                continue;
            }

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
    // Repeat until success
    while (server->send_message(message) == -1)
    {
        // Check if it has disconnected and try to reconnect
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }

    return true;
}

/**
 * Performs the ally play
 * @param board Pointer to the game board
 * @returns Boolean representing the success of the operation
 */
bool ally_play_handler()
{
    char line = ' ';
    int column = -1;

    std::string message = "TIRO " + std::to_string(sequence) + " ";

    // Get the coordinates from user
    while (true)
    {
        system("clear");

        board->show_board();

        std::cout << "Linha (A-J): ";

        std::cin >> line;

        std::cout << "Coluna (1-10): ";

        // Check if the column is valid
        if (!(std::cin >> column))
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            wait_for_enter("Coluna inválida!");

            continue;
        }

        // Check if the coordinates are a valid play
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

    // Update the last sent message and sequence
    last_message = message;
    last_sent_sequence = sequence;

    bool hit = false;

    int result_sequence = 0;

    // Start the timer
    auto start = std::chrono::steady_clock::now();

    // Wait for the result
    while (true)
    {
        // Check if the server has messages
        if (server->has_message())
        {
            // Get a message from the server
            std::string reply = server->get_message();

            // Check for error replies
            if (reply.rfind("ERRO", 0) == 0)
            {
                std::cout << reply << "\n";
                return false;
            }

            // Check if it is a result message
            if (reply.rfind("RESULTADO", 0) == 0)
            {
                // Try to extract the sequence number
                try
                {
                    size_t space_pos = reply.find(' ', 10);

                    if (space_pos == std::string::npos)
                        throw("");

                    std::string seq_str = reply.substr(10, space_pos - 10);
                    size_t index = 0;
                    result_sequence = std::stoi(seq_str, &index);

                    if (index != seq_str.size())
                        throw("");
                }
                catch (...)
                {
                    message_handler("ERRO número de sequência inválido!");
                    continue;
                }

                // Check if the sequence numbers match
                if (result_sequence != sequence)
                    continue;

                // Check for unexpected message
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
                    hit = true;

                // Register the result
                board->ally_shot(line, column, hit);

                system("clear");

                board->show_board();

                // Display the shot results
                if (reply.find("AFUNDOU") != std::string::npos)
                    std::cout << reply.substr(reply.find("AFUNDOU")) << "\n\n";

                if (reply.find("ACERTOU") != std::string::npos)
                    std::cout << reply.substr(reply.find("ACERTOU")) << "\n\n";

                if (reply.find("AGUA") != std::string::npos)
                    std::cout << reply.substr(reply.find("AGUA")) << "\n\n";

                // Check if the game has ended
                if (reply.find("FIM") != std::string::npos)
                    board->set_game_over();

                // Update the sequence number
                sequence++;

                return true;
            }
        }

        // Check for reply timeout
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
 * @returns Boolean representing the success of the operation
 */
bool enemy_play_handler()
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

            // Check for errors
            if (message.rfind("ERRO ", 0) == 0)
            {
                std::cout << message << '\n';
                continue;
            }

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
            if (enemy_sequence > 1 && shot_sequence == enemy_sequence - 1)
            {
                if (!message_handler(last_reply))
                    return false;

                continue;
            }

            // Check if the sequence number matches the expected one
            if (shot_sequence != enemy_sequence)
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
            std::string reply = "RESULTADO " + std::to_string(enemy_sequence) + " ";

            // Perform the play
            std::string result = board->enemy_shot(line, column);

            // Check if an error happened
            if (result.rfind("ERRO ", 0) == 0)
            {
                // Send the error
                if (!message_handler(result))
                    return false;

                continue;
            }

            last_received_sequence = shot_sequence;

            // Append the result to the reply
            reply.append(result);

            // Save the reply for later usage
            last_reply = reply;

            // Send reply
            if (!message_handler(reply))
                return false;

            // Increment the sequence number
            enemy_sequence++;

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
    // Send the farewell message without validation
    server->send_message("TCHAU");

    // Start a timer
    auto start = std::chrono::steady_clock::now();

    while (true)
    {
        // Check if the server received the farewell from peer
        if (server->has_message() && server->get_message() == "TCHAU")
            break;

        // Check if the peer already disconnected
        if (!server->is_connected())
            break;

        // Check for timeout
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

            // Check for errors
            if (message.rfind("ERRO ", 0) == 0)
            {
                std::cout << message << '\n';
                continue;
            }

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

/**
 * Handles the reconnection resume process
 * @returns Boolean representing the operation's success
 */
bool resume_handler()
{
    in_game = false;

    // Send resume message
    if (!message_handler("RETOMAR " + std::to_string(last_sent_sequence) + " " + std::to_string(last_received_sequence)))
        return false;

    int attempts = 1;

    // Wait for the peer response
    while (attempts <= MAX_ATTEMPTS)
    {
        // Check for messages
        if (server->has_message())
        {
            attempts++;

            std::string message = server->get_message();

            // Check if an error happened
            if (message.rfind("ERRO ", 0) == 0)
            {
                std::cout << message << '\n';
                continue;
            }

            // Check for malformed resume message
            if (message.rfind("RETOMAR ", 0) != 0 || message.size() <= 9)
            {
                message_handler("ERRO Formatação errada ao retomar!");
                continue;
            }

            // Check for resume message
            if (message.rfind("RETOMAR ") == 0)
            {
                int peer_sent_sequence = 0;
                int peer_received_sequence = 0;

                // Try to extract the numbers
                try
                {
                    // Find the spaces
                    size_t first_space = message.find(' ');
                    size_t last_space = message.find_last_of(' ');

                    if (last_space <= first_space + 1)
                        throw("");

                    size_t index;

                    // Extract the peer sent sequence
                    peer_sent_sequence = std::stoi(message.substr(first_space + 1, last_space - first_space - 1), &index);

                    // Check the peer sent sequence format
                    if (index != message.substr(first_space + 1, last_space - first_space - 1).size())
                        throw("");

                    // Extract the peer received sequence
                    peer_received_sequence = std::stoi(message.substr(last_space + 1), &index);

                    // Check the peer received sequence format
                    if (index != message.substr(last_space + 1).size())
                        throw("");
                }
                catch (...)
                {
                    message_handler("ERRO Formatação errada ao retomar!");
                    continue;
                }

                in_game = true;

                // Check if the sequence is desyncronized
                if (peer_sent_sequence < last_received_sequence || peer_sent_sequence > last_received_sequence + 1)
                {
                    message_handler("ERRO sequência dessincronizada!");
                    return false;
                }

                // Check if the last message was not received
                if (last_sent_sequence > peer_received_sequence && !last_message.empty())
                    if (!message_handler(last_message))
                        return false;

                return true;
            }
        }

        // Try to reconnect if disconnected
        if (!server->is_connected() && !reconnection_handler())
            return false;

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    return false;
}