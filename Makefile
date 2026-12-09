default:
	gcc src/main.c -o FPS2.bin -lraylib -lX11 -lm
clean:
	rm FPS2.bin
