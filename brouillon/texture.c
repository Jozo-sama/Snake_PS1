#include <sys/types.h>//les typedef
#include <libgte.h>//inclut parce que libgpu depend de lui
#include <libgpu.h>//le header pour le gpu
#include <libcd.h>
#include <libetc.h>//fourni quelques fonctions qui controle l'affichage
#define ORDERINGTABLELENGTH 8 //une taile de 8 pour le moment

//define environment pairs and buffer counter
	DISPENV disp[2]; //display environment
	DRAWENV draw[2]; //draw environment
	int db;
	int orderingTable[2][ORDERINGTABLELENGTH];//on a besoin de 2 orderingTable pour les 2 framebuffers
	char primitiveBuffer[2][32768];//2 tableaux de primitives buffer à cause du double buffer
	char *nextPrimitive;//pointe vers la prochaine primitive et ou elle doit être écrite
	TILE *tile;//un pointeur vers un rectangle
	TILE *redTile;//un rectangle rouge
	SPRT *card;//on va dessiner une carte

	extern int tim_my_image[];//mon tableau pour les textures
	//garder les coordonnées de tim pour plus tard
	int tim_mode;
	RECT tim_prect, tim_crect;
	int tim_uoffs, tim_voffs;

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

	

	db = 0;//s'assurer que db commence à 0

	//initialiser le pointeur de debut primitivebuffer
	nextPrimitive = primitiveBuffer[0];//nextPrimitive pointe tout simplement vers la première adresse du tableau

	//on charge les textures
	loadStuff();

	//les setpage
	draw[0].tpage = getTPage(tim_mode&0x3, 0, tim_prect.x, tim_prect.y);
	draw[1].tpage = getTPage(tim_mode&0x3, 0, tim_prect.x, tim_prect.y);

	//pour appliquer les environnement
	PutDispEnv(&disp[0]);
	PutDrawEnv(&draw[0]);
}

void display(void){//fonction qui dessine le rendu du jeu
	//attendre que le gpu finisse de dessiner et soit dans le mode v-blank avant de dessiner
	DrawSync(0);//on attend que le gpu a fini de desssiner
	VSync(0);//on attend qu'il soit en v-blank

	//pour appliquer les environnement
	PutDispEnv(&disp[db]);
	PutDrawEnv(&draw[db]);

	SetDispMask(1);//on reactive l'affichage
	//----------------------------------------------commence à dessiner les éléments ici

	ClearOTagR(orderingTable[db], ORDERINGTABLELENGTH);//on reset l'orderingTable
	nextPrimitive = primitiveBuffer[db];//ici next primitive se replace au debut du tableau

	card = (SPRT*)nextPrimitive;
	setSprt(card);//on initialise la primitive
	setXY0(card, 180, 32);//la position
	setWH(card, 64, 64);//la dimension
	setUV0(card, tim_uoffs, tim_voffs);
	setClut(card, tim_crect.x, tim_crect.y);
	setRGB0(card, 128, 128, 128);
	addPrim(orderingTable[db], card);

	nextPrimitive += sizeof(SPRT);

	tile = (TILE*)nextPrimitive;//maintenant le pointeur de cette primitive contient tout simplement l'adresse du tableau

	setTile(tile);//on initialise la primitive
	setXY0(tile, 32, 32);//on donne la position du rectangle
	setWH(tile, 64, 64);//on donne la dimension de la primitive
	setRGB0(tile, 255, 255, 0);//on specifie la couleur du rectangle
	//on va maintenant ajouter à notre orderingTable
	addPrim(orderingTable[db], tile);//on ajoute la primitive ainsi que sa primitive

	nextPrimitive += sizeof(TILE);//on fait avancer le pointeur vers la prochaine primitive avant d'ajouter la nouvelle

	//dessinons un 2ème rectangle de couleur rouge
	redTile = (TILE*)nextPrimitive;
	setTile(redTile);//j'initialise le rectangle
	setXY0(redTile, 100, 32);//coordonnées
	setWH(redTile, 64, 64);//dimensions
	setRGB0(redTile, 255, 0, 0);

	addPrim(orderingTable[db], redTile);//j'ajoute mon rectangke à l'ordered table
	nextPrimitive += sizeof(redTile);//je fais avancer le pointeur pour la prochaine adresse du ordering table

	DrawOTag(orderingTable[db] + ORDERINGTABLELENGTH - 1);//on commence à dessiner l'ordering table à partir du dernier élément en ayant preciser sa taile

	//-------------------------------------------fin du dessin des éléments ici
	//on switch le curser sur le buffer
	db = !db;//inverse le 0 en 1 et vis versa
}

void loadTexture(u_long *timFile, TIM_IMAGE *timImage){//permet de charger une texture
	OpenTIM(timFile);//on ouvre le fichier 
	ReadTIM(timImage);//on charge les informations de la texture dans le TIM_IMAGE

	//charge les données des pixel dans le framebuffer
	LoadImage(timImage->prect, (u_long*)timImage->paddr);
	DrawSync(0);//on attend que le gpu finisse de dessiner

	//charge aussi les données du clut dans le framebuffer
	if(timImage->mode & 0x8){
		LoadImage(timImage->crect, (u_long*)timImage->caddr);
		DrawSync(0);//on attend encore qu'il finisse de dessiner le clut
	}
}

void loadStuff(void){
	TIM_IMAGE my_image;//ma tim image
	loadTexture((u_long*)tim_my_image, &my_image);//on charge la texture

	//copy the tim coordonates
	tim_prect = *my_image.prect;
	tim_crect = *my_image.crect;
	tim_mode = my_image.mode;

	// Calculate U,V offset for TIMs that are not page aligned
    tim_uoffs = (tim_prect.x%64)<<(2-(tim_mode&0x3));
    tim_voffs = (tim_prect.y&0xff);
}

int main(){
	
	initialize();//initialise la console
	while(1){
		display();//la boucle du jeu
	}
	return 0;
}