all : WinOperation.o basic_func.o
	g++ -g WinOperation.o basic_func.o -lole32 -loleaut32 -lshell32 -o WinOperation
WinOperation.o : WinOperation.cpp
	g++ -c WinOperation.cpp
basic_func.o : basic_func.cpp
	g++ -c basic_func.cpp
clean :
	del *.o *.exe