default:
	rm -f game
	gcc main.c -o game \
		-lraylib\
		-lGL\
		-lm\
		-lpthread\
		-ldl\
		-lrt\
		-lX11\
		-Wall -Wextra
	./game
ex:
	rm -f example
	gcc example.c -o example \
		-lraylib\
		-lGL\
		-lm\
		-lpthread\
		-ldl\
		-lrt\
		-lX11\
		-Wall -Wextra
	./example
	# gcc game.c -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
		# -I./include \
		# -L./lib -lraylib\
