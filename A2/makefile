all: agent customer

agent: agent.cpp
	g++ -Wall -o agent agent.cpp

customer: customer.cpp
	g++ -Wall -o customer customer.cpp

run: all
	@read -p "Enter number of Tickets: " t; \
	read -p "Enter number of Persons: " n; \
	./agent $$t $$n

clean:
	rm -f agent customer request.txt
