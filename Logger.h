//summary of all the severity option
enum LOG_LEVEL {
    DEBUG,
    WARNING,
    ERROR,
    CRITICAL
};

//predefine all the used functions here
int InitializeLog();
void SetLogLevel(LOG_LEVEL level);
void Log(LOG_LEVEL level, const char* prog, const char* func, int line, const char* message);
void ExitLog();

