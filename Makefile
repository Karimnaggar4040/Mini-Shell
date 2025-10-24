## you have command.cc command.h tokenizer.cc tokenizer.h you need compile them and link
## them to one object file called  : "myshell" 
## so we should run make , that will create our object myshell ,
## ./myshell should run your application 

all: myshell

myshell: command.o tokenizer.o
	g++ command.o tokenizer.o -o myshell

command.o: command.cc command.h
	g++ -c command.cc -o command.o

tokenizer.o: tokenizer.cc tokenizer.h
	g++ -c tokenizer.cc -o tokenizer.o

clean:
	rm *.o myshell