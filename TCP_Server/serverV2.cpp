#include <iostream>
#include <thread>
#include <vector>
#include <mutex>
#include <string>
#include <map>
#include <algorithm>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

#define RED 12
#define GREEN 10
#define WHITE 7

void server_message_colour(string server_message, int color) {
    HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    SetConsoleTextAttribute(hConsole, color);          
    cout << server_message << endl;                    
    SetConsoleTextAttribute(hConsole, WHITE);              
}

string getCurrentTime() {
    time_t current_time = time(nullptr);
    char time_buffer[100];
    strftime(time_buffer, sizeof(time_buffer), "%H:%M:%S", localtime(&current_time));
    return string(time_buffer);
}

const int SERVER_PORT = 8080;

// Store connected clients
map<SOCKET, string> clients;
mutex clients_mutex;

void broadcast_message(const string& message, SOCKET sender_socket) {
    lock_guard<mutex> lock(clients_mutex);
    for (auto& client : clients) {
        // Send to all clients except sender (they see their own message locally)
        if (client.first != sender_socket) {
            send(client.first, message.c_str(), message.length(), 0);
        }
    }
}

void handle_client(SOCKET clientSocket) {
    char buffer[1024];
    int bytesReceived;
    const char* prompt = "Enter your username: ";
    send(clientSocket, prompt, strlen(prompt), 0);
    
    // Receive the username
    char usernameBuffer[1024] = {0};
    int usernameLength = recv(clientSocket, usernameBuffer, sizeof(usernameBuffer) - 1, 0);
    if (usernameLength <= 0) {
        server_message_colour("Failed to receive username.", RED);
        closesocket(clientSocket);
        return;
    }
    usernameBuffer[usernameLength] = '\0';
    string username(usernameBuffer);
    
    // Remove any trailing newline/carriage return
    username.erase(remove(username.begin(), username.end(), '\r'), username.end());
    username.erase(remove(username.begin(), username.end(), '\n'), username.end());
    
    // Store client in map
    {
        lock_guard<mutex> lock(clients_mutex);
        clients[clientSocket] = username;
    }
    
    server_message_colour("Client connected as: " + username, GREEN);
    
    // Send welcome message
    string welcome = "Welcome!\n";
    send(clientSocket, welcome.c_str(), welcome.length(), 0);
    
    // Notify all users about new connection
    string join_message = "[" + getCurrentTime() + "] " + username + " joined the chat\n";
    broadcast_message(join_message, clientSocket);
       
    // Receive and broadcast messages
    while ((bytesReceived = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        buffer[bytesReceived] = '\0';
        
        // Remove trailing newlines
        string message_text(buffer);
        message_text.erase(remove(message_text.begin(), message_text.end(), '\r'), message_text.end());
        message_text.erase(remove(message_text.begin(), message_text.end(), '\n'), message_text.end());
        
        string log_time = getCurrentTime();
        
        // Log to server console
        cout << "[" << log_time << "] <" << username << ">: " << message_text << endl;
        
        // Broadcast to all OTHER clients (sender sees it locally)
        string broadcast_msg = "[" + log_time + "] <" + username + ">: " + message_text + "\n";
        broadcast_message(broadcast_msg, clientSocket);
    }
    
    // Remove client from map
    {
        lock_guard<mutex> lock(clients_mutex);
        clients.erase(clientSocket);
    }
    
    // Notify all users about disconnect
    string leave_message = "[" + getCurrentTime() + "] " + username + " left the chat\n";
    broadcast_message(leave_message, clientSocket);
    
    server_message_colour("Client " + username + " disconnected.", RED);
    closesocket(clientSocket);
}

int main() {
    WSADATA wsaData;
    int wsaResult = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (wsaResult != 0) {
        cout << "WSAStartup failed: " << wsaResult << endl;
        return 1;
    }
    else {
        cout << "WSAStartup greenlight" << endl;
    }
    
    SOCKET serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
    else{
        cout << "Socket startup greenlight" << endl;
    }
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(SERVER_PORT);
    
    if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Bind failed: " << WSAGetLastError() << endl;
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    else{
        cout << "binding greenlight" << endl;
    }
    
    if(listen(serverSocket, SOMAXCONN) == SOCKET_ERROR){
        cout << "listen(): Error listening on socket: " << WSAGetLastError() << endl;
    } else {
        cout << "listen() is OK!, I'm waiting for new connections..." << endl;
    }

    while (true) {
        sockaddr_in clientAddr;
        int clientSize = sizeof(clientAddr);
        SOCKET clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientSize);
        if (clientSocket == INVALID_SOCKET) {
            cout << "accept() failed: " << WSAGetLastError() << endl;
            continue;
        }
        server_message_colour("Client connected!", GREEN);
       
        // Start a new thread to handle this client
        thread client_thread(handle_client, clientSocket);
        client_thread.detach();
    }
    
    closesocket(serverSocket);
    WSACleanup();
    return 0;
}