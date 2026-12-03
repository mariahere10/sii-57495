// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <pthread.h>

#define FIFO_SERV_CLIENTE "/tmp/FIFO_SERV_CLIENTE" //servidor -> cliente (coordenadas)
#define FIFO_CLIENTE_SERV "/tmp/FIFO_CLIENTE_SERV" //cliente -> servidor (teclas)

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	close (fd);
	close (fdCoord);
	close (fdTeclas);
	unlink (FIFO_SERV_CLIENTE);
	//munmap(pdatos, sizeof(DatosMemCompartida));
}

void CMundo::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	
	//pasar datos al bot y obedecer su accion
	/*pdatos->esfera = esfera;
	pdatos->raqueta1 = jugador1;
	if(pdatos->accion == 1)
		OnKeyboardDown('w', 0, 0);
	else if (pdatos->accion == -1)
		OnKeyboardDown('s', 0, 0);
	else 
		jugador1.velocidad.y = 0;*/
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);
	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		
		char cad[100];
		sprintf(cad,"Jugador 2 marca 1 punto, lleva un total de %d puntos.\n",puntos2);
		write (fd,cad,strlen(cad));
		
		//if(puntos2 == 3) exit (0);
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		
		char cad[100];
		sprintf(cad,"Jugador 1 marca 1 punto, lleva un total de %d puntos.\n",puntos1);
		write (fd,cad,strlen(cad));
		
		//if(puntos1 == 3) exit (0);
	}
	
	//Practica4 : enviar las coordenadas al cliente (mensaje de tamano fijo, 200 bytes)
	char msg[200];
	memset(msg, 0, sizeof(msg));
	sprintf(msg, "%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	write (fdCoord, msg, sizeof(msg));
	
	if (puntos1 == 3 || puntos2 == 3) exit (0);
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

//Funcion que ejecuta el hilo: solo llama al metodo de la clase
void* hilo_comandos (void* d)
{
	CMundo* p = (CMundo*) d;
	p->RecibeComandosJugador();
	return NULL;
}

//Bucle del hilo: lee las teclas que manda el cliente y mueve las raquetas
void CMundo::RecibeComandosJugador()
{
	//esperar a que el cliente cree la FIFO y la abra para escribir
	while ((fdTeclas = open (FIFO_CLIENTE_SERV, O_RDONLY)) < 0) usleep (100000);
	
	while(1)
	{
		usleep(10);
		unsigned char key;
		if (read(fdTeclas, &key, 1) <= 0)
			break; //el cliente ha cerrado la FIFO
		if(key == 's') jugador1.velocidad.y = -4;
		if(key == 'w') jugador1.velocidad.y = 4;
		if(key == 'x') jugador1.velocidad.y = 0; // 'x' = parar raqueta 1 (accion "nada" del bot)
		if(key == 'l') jugador2.velocidad.y = -4;
		if(key =='o') jugador2.velocidad.y =4;
	}
}

void CMundo::Init()
{
	puntos1 = 0;
	puntos2 = 0;
	fdTeclas = -1;
	
	//FIFO hacia el logger
	fd = open("FIFO_LOGGER", O_WRONLY); 
	
	//borrar restos de ejecuciones anteriores
	unlink (FIFO_SERV_CLIENTE);
	unlink (FIFO_CLIENTE_SERV);
	
	//FIFO servidor -> cliente: la crea el servidor y espera a que el cliente la abra
	if (mkfifo (FIFO_SERV_CLIENTE, 0666) < 0) {
		perror ("No puede crearse la FIFO servidor -> cliente");
		exit(1);
	}
	fdCoord = open(FIFO_SERV_CLIENTE, O_WRONLY);
	if (fdCoord < 0) {
		perror("No puede abrirse la FIFO servidor -> cliente");
		exit(1);
	}
	
	/*int fdMem = open("/tmp/datosBot.txt", O_RDWR | O_CREAT | O_TRUNC, 0666);
	if(fdMem<0){
		perror("No puede crearse el fichero de memoria compartida");
		exit(1);
	}
	ftruncate(fdMem, sizeof(DatosMemCompartida));
	pdatos = (DatosMemCompartida *)mmap(NULL, sizeof(DatosMemCompartida), PROT_READ | PROT_WRITE, MAP_SHARED, fdMem, 0);
	close(fdMem);
	if(pdatos == MAP_FAILED) {
		perror("Error en la proyeccion del fichero");
		exit(1);
	}
	pdatos->accion = 0;
	*/
	
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;
	
	//crear el hilo que recibe las teclas del cliente
	pthread_create (&thid1, NULL, hilo_comandos, this);
}
