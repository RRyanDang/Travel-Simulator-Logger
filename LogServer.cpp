#include <iostream>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h>
#include <cstring>
#include <fstream>
#include <ctime>

using namespace std;

//udp address, port
const int PORT = 1154;
const int BUF_LEN = 2048;
const char SERVER_LOG_FILE[] = "server_log.txt";

bool is_running = true;
int server_fd;//used for socket

int currentLogLevel = -1;  //global log level variable

pthread_mutex_t lock_x; //mutex
pthread_t tid; //thread

// Function declarations
void* recv_func(void* arg);
void dumpLogFile();
void setLogLevel(int level);
int getLogSeverity(const char* logMsg);

int main() {
    // Create UDP socket
    struct sockaddr_in server_addr;
    server_fd = socket(AF_INET, SOCK_DGRAM, 0); //initialize server fd
    if (server_fd < 0) { //check its status
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }
    // Make socket non-blocking, part of requirements
    if (fcntl(server_fd, F_SETFL, O_NONBLOCK) < 0) {
        perror("Error setting non-blocking mode");
        close(server_fd);
        exit(EXIT_FAILURE);
    }
    //server address, part of setting up socket
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    // Bind the socket
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    cout << "Server started on port " << PORT << endl;

    pthread_mutex_init(&lock_x, NULL);

    // Start receive thread for any incoming data
    if (pthread_create(&tid, NULL, recv_func, NULL) != 0) {
        perror("Failed to create receive thread");
        close(server_fd);
        exit(EXIT_FAILURE);
    }

    // Main menu
    int option; //take user's input
    while (is_running) { //run infinitely
        cout << "\n--- Server Menu ---" << endl;
        cout << "1. Set log level" << endl;
        cout << "2. Dump log file" << endl;
        cout << "0. Shut down" << endl;
        cout << "Choose an option: ";
        cin >> option;

        switch (option) {
        case 1: {
            int level;
            cout << "Enter log level (0: DEBUG, 1: WARNING, 2: ERROR, 3: CRITICAL): ";
            cin >> level;
            setLogLevel(level);
            break;
        }
        case 2:
            dumpLogFile();
            break;
        case 0:
            is_running = false;
            break;
        default:
            cout << "Invalid option. Try again." << endl;
        }
    }

    // Clean up afterwards
    cout << "Shutting down server..." << endl;
    pthread_join(tid, NULL);
    close(server_fd);
    pthread_mutex_destroy(&lock_x);

    return 0;
}

// Function to receive logs, filter them by log level, and write to the server log file
void* recv_func(void* arg) {
    char buf[BUF_LEN];
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);

    //open the file
    ofstream logFile(SERVER_LOG_FILE, ios::app);
    if (!logFile.is_open()) {
        cerr << "Failed to open log file" << endl;
        return nullptr;
    }

    while (is_running) {
        //always wait for new machine to choose a severity first, before taking logs info from the logger.cpp
        if (currentLogLevel == -1) { //it will be stuck on forever unless a severity is provided
            sleep(1);
            continue;
        }
        //receive info
        int len = recvfrom(server_fd, buf, BUF_LEN, 0, (struct sockaddr*)&client_addr, &addrlen);
        if (len > 0) {
            buf[len] = '\0';  // Null-terminate the string
            int severity = getLogSeverity(buf);

            //the logger.cpp should have handled this already, but this is to ensure further
            if (severity >= currentLogLevel) {  // Filter by log level
                time_t now = time(0);
                char* dt = ctime(&now);

                //mutex to lock and unlock shared resource when being used
                pthread_mutex_lock(&lock_x);
                logFile << "[" << dt << "] " << buf;
                logFile.flush();
                pthread_mutex_unlock(&lock_x);

                cout << "Received log: " << buf;
            }
        }
        else {
            sleep(1);
        }
    }
    //when terminated, close off everything
    logFile.close();
    return nullptr; //return nothing
}

// Function to dump the server log file to the screen
void dumpLogFile() {
    ifstream logFile(SERVER_LOG_FILE);
    if (!logFile.is_open()) {
        cerr << "Failed to open log file for reading" << endl;
        return;
    }

    cout << "\n--- Server Log ---" << endl;
    string line;
    while (getline(logFile, line)) {
        cout << line << endl;
    }

    logFile.close();
    cout << "\nPress any key to continue..." << endl;
    cin.ignore();
    cin.get();
}

//Function to send the new log level to the logger and update server log level
void setLogLevel(int level) {
    if (level < 0 || level > 3) {
        cout << "Invalid log level. Use 0 (DEBUG) to 3 (CRITICAL)." << endl;
        return;
    }

    currentLogLevel = level;  // Update server log level

    struct sockaddr_in client_addr;
    memset(&client_addr, 0, sizeof(client_addr));

    client_addr.sin_family = AF_INET;
    client_addr.sin_addr.s_addr = inet_addr("127.0.0.1");  // Localhost
    client_addr.sin_port = htons(PORT);

    char buf[BUF_LEN];
    memset(buf, 0, BUF_LEN);

    sprintf(buf, "Set Log Level=%d", level);

    int len = sendto(server_fd, buf, strlen(buf) + 1, 0, (struct sockaddr*)&client_addr, sizeof(client_addr));
    if (len < 0) {
        perror("Failed to send log level update");
    }
    else {
        cout << "Log level updated to " << level << endl;
    }
}

//Function to determine the log severity from the log message
int getLogSeverity(const char* logMsg) {
    if (strstr(logMsg, "DEBUG")) return 0;
    if (strstr(logMsg, "WARNING")) return 1;
    if (strstr(logMsg, "ERROR")) return 2;
    if (strstr(logMsg, "CRITICAL")) return 3;
    return 0;  // Default to DEBUG if no severity found
}
