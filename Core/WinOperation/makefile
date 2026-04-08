all : WinOperation.o basic_func.o exceptions.o
	g++ -g -static WinOperation.o basic_func.o exceptions.o -lole32 -loleaut32 -lshell32 -o WinOperation
WinOperation.o : WinOperation.cpp
	g++ -g -c WinOperation.cpp
basic_func.o : basic_func.cpp
	g++ -g -c basic_func.cpp
exceptions.o : exceptions.cpp
	g++ -g -c exceptions.cpp
clean :
	del *.o *.exe