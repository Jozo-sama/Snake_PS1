#include <sys/types.h>//les typedef
#include <libgte.h>//inclut parce que libgpu depend de lui
#include <libgpu.h>//le header pour le gpu
#include <libcd.h>
#include <libetc.h>//fourni quelques fonctions qui controle l'affichage

//define environment pairs and buffer counter
	DISPENV disp[2]; //display environment
	DRAWENV draw[2]; //draw environment
	int db;

void initialize(void){//fonction qui initialise la console
	ResetGraph(0);//reintialise le GPU et active les interruptions

	SetDefDispEnv(&disp[0], 0, 0, 320, 240);//definit la dimension de l'écran d'affichage display area
	SetDefDispEnv(&disp[1], 0, 240, 320, 240);

	SetDefDrawEnv(&draw[0], 0, 240, 320, 240);//on definit l'aire de dessin
	SetDefDrawEnv(&draw[1], 0, 0, 320, 240);

	//specifier une couleur d'arrière plan
	setRGB0(&draw[0], 63, 0, 127);//definit une couleur d'arrière plan du drawArea
	setRGB0(&draw[1], 63, 0, 127);//definit une couleur d'arrière plan du drawArea

	//active le clear le background clear
	draw[0].isbg = 1;
	draw[1].isbg = 1;

	//pour appliquer les environnement
	PutDispEnv(&disp[0]);
	PutDrawEnv(&draw[0]);

	db = 0;//s'assurer que db commence à 0

	//charger la texture interne
	FntLoad(960, 0);
	FntOpen(0, 8, 320, 224, 0, 100);//on cree le texte stream
}

void display(void){//fonction qui dessine le rendu du jeu
	//attendre que le gpu finisse de dessiner et soit dans le mode v-blank avant de dessiner
	DrawSync(0);//on attend que le gpu a fini de desssiner
	VSync(0);//on attend qu'il soit en v-blank

	//on switch le curser sur le buffer
	db = !db;//inverse le 0 en 1 et vis versa

	//pour appliquer les environnement
	PutDispEnv(&disp[db]);
	PutDrawEnv(&draw[db]);

	SetDispMask(1);//on reactive l'affichage
}

int main(){
	
	initialize();//initialise la console
	while(1){
		FntPrint("HELLO WORLD!");
		FntFlush(-1);
		display();//la boucle du jeu
	}
	return 0;
}