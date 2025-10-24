#include <iostream>
#include <thread>
#include <string>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#pragma comment(lib, "ws2_32.lib")
using namespace std;

#define GREEN 10
#define WHITE 7

string username;
HANDLE hConsole;

void set_color(int color) {
    SetConsoleTextAttribute(hConsole, color);
}

void display_prompt() {
    set_color(GREEN);
    cout << "<" <<username << "> " ;
    set_color(WHITE);
    cout.flush();
}

void receive_messages(SOCKET clientSocket) {
    char buffer[1024];
    int bytesReceived;
   
    while ((bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytesReceived] = '\0';
        
        // Move to beginning of line and clear it
        cout << "\r" << string(80, ' ') << "\r";
        
        // Print the received message
        cout << buffer;
        if (buffer[bytesReceived-1] != '\n') {
            cout << endl;
        }
        
        // Redisplay the prompt
        display_prompt();
    }
   
    cout << "\nConnection Terminated :(." << endl;
}

int main() {
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    
    // Initialize Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        cout << "WSAStartup failed" << endl;
        return 1;
    }
   
    // Create socket
    SOCKET clientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (clientSocket == INVALID_SOCKET) {
        cout << "Socket creation failed: " << WSAGetLastError() << endl;
        WSACleanup();
        return 1;
    }
   
    // Server address
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
    serverAddr.sin_port = htons(8080);
   
    // Connect to server
    if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        cout << "Connection failed: " << WSAGetLastError() << endl;
        closesocket(clientSocket);
        WSACleanup();
        return 1;
    }
   
    // Receive username prompt
    char buffer[1024];
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        cout << buffer;
    }
   
    // Get username from user
    getline(cin, username);
    send(clientSocket, username.c_str(), username.length(), 0);
   
    // Receive welcome message and initial messages
    bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    if (bytesReceived > 0) {
        buffer[bytesReceived] = '\0';
        cout << buffer;
    }
    
    cout << "You can begin chatting ..." << endl;
   
    // Start receiving thread
    thread receive_thread(receive_messages, clientSocket);
    receive_thread.detach();
   
    // Small delay to ensure receive thread is ready
    Sleep(100);
   
    // Main input loop
    string input;
    while (true) {
        display_prompt();
        
        if (!getline(cin, input)) {
            break;
        }
        
        if (input == "/quit") {
            break;
        }
       
        if (send(clientSocket, input.c_str(), input.length(), 0) == SOCKET_ERROR) {
            cout << "Send failed: " << WSAGetLastError() << endl;
            break;
        }
    }
   
    // Cleanup
    closesocket(clientSocket);
    WSACleanup();
   
    return 0;
}