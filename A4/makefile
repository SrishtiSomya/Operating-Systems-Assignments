make: ludo.cpp board.cpp players.cpp
	g++ -o ludo ludo.cpp
	g++ -o board board.cpp
	g++ -o players players.cpp

run: make
	@read -p "Enter the number of players: " num; ./ludo $$num

clean:
	rm -f ludo players board
