main.exe: main.c
	gcc -Wall -Wextra -I./raylib/include -I./chipmunk/include -o main main.c -L./raylib/lib -lraylib -lopengl32 -lgdi32 -lwinmm -L./chipmunk/lib -lchipmunk