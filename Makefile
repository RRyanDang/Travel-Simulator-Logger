CC=g++
CFLAGS=-I
CFLAGS+=-Wall
FILES=Logger.cpp
FILES+=Automobile.cpp
FILES+=TravelSimulator.cpp
LIBS=-lpthread
logserverFile=LogServer.cpp

travel: $(FILES)
	$(CC) $(CFLAGS) $^ -o $@ $(LIBS)
logserver: $(logserverFile)
	$(CC) $(CFLAGS) $(logserverFile) -o logserver
clean:
	rm -f *.o travel logserver
	
all: travel logserver
