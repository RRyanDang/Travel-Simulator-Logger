#include "Logger.h"
#include <arpa/inet.h>
#include <iostream>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <signal.h>
#include <cstring>
#include <pthread.h>
#include <ctime>

using namespace std;

const char IP_ADDR[] = "127.0.0.1"; //udp address
const int PORT = 1154; //udp port
const int BUF_LEN = 2048; //length of data
int logLevel = DEBUG;  // Default log level
bool is_running = false;
int fd;
struct sockaddr_in servaddr;
socklen_t socklen = sizeof(servaddr);

pthread_mutex_t lock_x;
pthread_t tid;

void* recv_func(void* arg);  // Receiver thread

int InitializeLog() { //this is like the starting step for the simulator
    cout << "Starting Log Service..." << endl;

    //set up socket with usual steps
    if ((fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        perror("Socket creation failed");
        return -1;
    }
    //address
    memset(&servaddr, 0, socklen);
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = inet_addr(IP_ADDR);
    servaddr.sin_port = htons(PORT);
    //non-blocking
    if (fcntl(fd, F_SETFL, O_NONBLOCK) < 0) {
        perror("Error setting non-blocking mode");
        close(fd);
        return 1;
    }
    //for share resources
    pthread_mutex_init(&lock_x, NULL);
    is_running = true;

    //create the thread
    if (pthread_create(&tid, NULL, recv_func, NULL) != 0) {
        perror("Thread creation failed");
        is_running = false;
        close(fd);
        return -1;
    }

    return 0;  // Success
}

void SetLogLevel(LOG_LEVEL level) {
    //simply lock and unloc to change the severity level
    pthread_mutex_lock(&lock_x);
    logLevel = level;
    pthread_mutex_unlock(&lock_x);
}

void Log(LOG_LEVEL level, const char* prog, const char* func, int line, const char* message) {
    pthread_mutex_lock(&lock_x);
    int currentLevel = logLevel;   // Get the latest log level
    pthread_mutex_unlock(&lock_x);

    if (level >= currentLevel) {
        char buf[BUF_LEN];
        memset(buf, 0, BUF_LEN);

        time_t now = time(0);
        char* dt = ctime(&now);
        dt[strlen(dt) - 1] = '\0';  // Remove newline from ctime

        char levelStr[][16] = { "DEBUG", "WARNING", "ERROR", "CRITICAL" };

        int len = snprintf(buf, BUF_LEN, "%s %s %s:%s:%d %s\n",
            dt, levelStr[level], prog, func, line, message);
        buf[len] = '\0';

        len = sendto(fd, buf, len, 0, (struct sockaddr*)&servaddr, socklen);
        if (len == -1) {
            perror("sendto failed");
        }
    }
}

void ExitLog() { //shut down
    cout << "Shutting down Log Service..." << endl;
    is_running = false;
    //close thread and socket
    pthread_join(tid, NULL);
    close(fd);
}

//receive and update severity from server
void* recv_func(void* arg) {
    char buf[BUF_LEN];
    const char* setLogCmd = "Set Log Level=";
    int cmdLen = strlen(setLogCmd);

    while (is_running) {
        int len = recvfrom(fd, buf, BUF_LEN, 0, (struct sockaddr*)&servaddr, &socklen);
        if (len > 0) {
            buf[len] = '\0';
            if (strncmp(buf, setLogCmd, cmdLen) == 0) {
                int newLevel = buf[cmdLen] - '0';
                if (newLevel >= DEBUG && newLevel <= CRITICAL) {
                    SetLogLevel((LOG_LEVEL)newLevel);
                    cout << "Log level updated to " << newLevel << endl;
                }
            }
        }
        sleep(1);
    }

    return NULL;
}
