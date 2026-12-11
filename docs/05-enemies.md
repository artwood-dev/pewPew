# Enemies

I set up a very basic Enemy Object
```c
typedef struct {
	Vector3 position;
	Vector3 up;
} Enemy;
```
I am storing the up direction, beccause I want the enemies to dangle around when they are shot, it will be covered in the next doc.

---
The apearance animation was very basic, inside the `HandleEvents` function I just added this
```c
			if(events->running) {
				if(events->eventParameter <= 1) {
					events->eventParameter+=deltaTime;
					events->enemyAltitude = 2*events->eventParameter - 2;
				}
				if(events->eventParameter > 1) {
					events->enemyAltitude = 0;
					events->running = false;
				}
			}
			break;
```
Yeah, it makes mor sense in the `main.c` file.

---
The enemies are declared as such
```c
	Enemy enemies[6] = {
		{(Vector3){20, 2, 5},(Vector3){0,1,0}},
		{(Vector3){-20, 2, 22},(Vector3){0,1,0}},
		{(Vector3){22, 3, 12.5},(Vector3){0,1,0}},
		{(Vector3){-22, 3, 15.5},(Vector3){0,1,0}},
		{(Vector3){-20, 0, -20},(Vector3){0,1,0}},
		{(Vector3){20, 0, -8},(Vector3){0,1,0}}
	};
```
and then drawn as such
```c
			for(int i=0; i<6; i++) {
				DrawModel(
						enemy,
						Vector3Add(
							enemies[i].position,
							(Vector3){0, events.enemyAltitude, 0}
							), 
						1, PINK
						);
			}
```
