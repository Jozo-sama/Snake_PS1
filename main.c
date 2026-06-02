#include <sys/types.h>//les typedef
#include <libgte.h>//inclut parce que libgpu depend de lui
#include <libgpu.h>//le header pour le gpu
#include <libcd.h>
#include <libetc.h>//fourni quelques fonctions qui controle l'affichage
#include <stdlib.h>//pour quelques fonctions de bases
#include <stdio.h>//input output
#define ORDERINGTABLELENGTH 100 //une taile de 8 pour le moment
#define FPS 15
#define SNAKEMAXSIZE 100//la taille maximale du serpent
#define MAXITERATION 1000//le nombre d'itération maximale lorsque l'on cherche une nouvelle position de la pomme

// Pad stuff (omit when using PSn00bSDK)
#define PAD_SELECT      1
#define PAD_L3          2
#define PAD_R3          4
#define PAD_START       8
#define PAD_UP          16
#define PAD_RIGHT       32
#define PAD_DOWN        64
#define PAD_LEFT        128
#define PAD_L2          256
#define PAD_R2          512
#define PAD_L1          1024
#define PAD_R1          2048
#define PAD_TRIANGLE    4096
#define PAD_CIRCLE      8192
#define PAD_CROSS       16384
#define PAD_SQUARE      32768

typedef struct _PADTYPE
{
    unsigned char	stat;
    unsigned char	len:4;
    unsigned char	type:4;
    unsigned short	btn;
    unsigned char	rs_x,rs_y;
    unsigned char	ls_x,ls_y;
} PADTYPE;
PADTYPE *pad;
u_char padBuffer[2][34];//2 tableaux pour les 2 controleurs

//define environment pairs and buffer counter
	DISPENV disp[2]; //display environment
	DRAWENV draw[2]; //draw environment
	int db;
	int orderingTable[2][ORDERINGTABLELENGTH];//on a besoin de 2 orderingTable pour les 2 framebuffers
	char primitiveBuffer[2][32768];//2 tableaux de primitives buffer à cause du double buffer
	char *nextPrimitive;//pointe vers la prochaine primitive et ou elle doit être écrite
	int frameCounter = 0;//va compter les framesdu jeu
	int running = 1;//la boucle du jeu
	int expandSnake = 0;//empeche le serpent de s'etendre plusieurs fois quand il mange une pomme

	extern u_long snake_image_tim[];//mon image au format tim
	
	struct Texture{//represente une texture qui sera utilisé pour dessiner un objet
		SPRT *texture;//représente la primitive d'une texture
		TIM_IMAGE image;
		int texture_mode;
		int texture_uoff, texture_voff;
		RECT texture_prect, texture_crect;
		int pos_x, pos_y, width, height;
	};
	//typedef struct Texture Texture;

	struct Texture snakeBody;//le snake se compose de 3 éléments

	struct Vec2{//un vecteur à 2 dimensions
		int x, y;
	};
	struct Vec2 snake[SNAKEMAXSIZE] = {{64, 64}, {48, 64}, {32, 64}};
	int snakeSize = 3;//la taille du serpent
	struct Vec2 snakeDirection = {16, 0};//la direction de déplacement du serpent
	struct Vec2 pomme;//la position de la pomme
	int score = 0;//le score du jeu

void drawTexture(struct Texture *texture){//fonction permettant de dessiner n'importe quelle texture
	DR_TPAGE *tpage;//une dr_tpage
	texture->texture = (SPRT*)nextPrimitive;
	setSprt(texture->texture);//on initialise la primitive
	setXY0(texture->texture, texture->pos_x, texture->pos_y);//on fixe la position
	setWH(texture->texture, texture->width, texture->height);//on fixe la dimension
	setUV0(texture->texture, texture->texture_uoff, texture->texture_voff);//on fixe la position de la texture à prendre par rapport au sprite
	setClut(texture->texture, texture->texture_crect.x, texture->texture_crect.y);//la position de la couleur de la palette
	setRGB0(texture->texture, 128, 128, 128);//mettre une couleur
	//addPrim(orderingTable[db], texture->texture);//ajouter à l'
	addPrim(orderingTable[db], texture->texture); // sprite par dessus
	nextPrimitive += sizeof(SPRT);
}

void loadTexture(u_long *timFile, struct Texture *texture){

	OpenTIM(timFile);//on ouvre le fichier 
	ReadTIM(&texture->image);//on charge les informations de la texture dans le TIM_IMAGE

	//charge les données des pixel dans le framebuffer
	LoadImage(texture->image.prect, (u_long*)texture->image.paddr);
	DrawSync(0);//on attend que le gpu finisse de dessiner

	//charge aussi les données du clut dans le framebuffer
	if(texture->image.mode & 0x8){
		LoadImage(texture->image.crect, (u_long*)texture->image.caddr);
		DrawSync(0);//on attend encore qu'il finisse de dessiner le clut
	}

	//copy the tim coordonates
	texture->texture_prect = *texture->image.prect;
	texture->texture_crect = *texture->image.crect;
	texture->texture_mode = texture->image.mode;
	texture->width = 16;//la largeur d'une texture qu'on va afficher
	texture->height = 16;//la hauteur d'une texture qu'on va afficher
}

void setPosAndOff(struct Texture *texture, int x, int y, int uoff, int voff){//permet de specifier la position ainsi que la dimension d'une texture
	texture->pos_x = x;
	texture->pos_y = y;
	texture->texture_uoff = uoff;
	texture->texture_voff = voff;
}

void drawBackground(){//on dessine l'arrière plan du jeu

	//on dessine les petits carrés
	//on commence par dessiner un premier grand carré
	TILE *firstTile, *secondTile, *tile;
	
	int i = 2;
	int j = 2;
	for(i ; i < 18; i++){
		for(j = 2 ; j < 13; j++){
			if( (i + j) % 2 == 0){//si la somme est paire on dessine le petiti triangle
				tile = (TILE*)nextPrimitive;
				setTile(tile);//on initialise la primitive
				setXY0(tile, i * 16, j * 16);//on donne la position du rectangle
				setWH(tile, 16, 16);//on donne la dimension de la primitive
				setRGB0(tile, 154, 202, 63);//on specifie la couleur du rectangle
				//on va maintenant ajouter à notre orderingTable
				addPrim(orderingTable[db], tile);//on ajoute la primitive ainsi que sa primitive

				nextPrimitive += sizeof(TILE);//on fait avancer le pointeur vers la prochaine primitive avant d'ajouter la nouvelle
			}
		}
	}

	secondTile = (TILE*)nextPrimitive;//maintenant le pointeur de cette primitive contient tout simplement l'adresse du tableau

	setTile(secondTile);//on initialise la primitive
	setXY0(secondTile, 32, 32);//on donne la position du rectangle
	setWH(secondTile, 256, 176);//on donne la dimension de la primitive
	setRGB0(secondTile, 175, 215, 70);//on specifie la couleur du rectangle
	//on va maintenant ajouter à notre orderingTable
	addPrim(orderingTable[db], secondTile);//on ajoute la primitive ainsi que sa primitive

	nextPrimitive += sizeof(TILE);//on fait avancer le pointeur vers la prochaine primitive avant d'ajouter la nouvelle

	firstTile = (TILE*)nextPrimitive;//maintenant le pointeur de cette primitive contient tout simplement l'adresse du tableau
	setTile(firstTile);//on initialise la primitive
	setXY0(firstTile, 16, 16);//on donne la position du rectangle
	setWH(firstTile, 288, 208);//on donne la dimension de la primitive
	setRGB0(firstTile, 87, 138, 52);//on specifie la couleur du rectangle
	//on va maintenant ajouter à notre orderingTable
	addPrim(orderingTable[db], firstTile);//on ajoute la primitive ainsi que sa primitive

	nextPrimitive += sizeof(TILE);//on fait avancer le pointeur vers la prochaine primitive avant d'ajouter la nouvelle

}

int checkFruit(int x, int y){//verifier que la nouvelle position de la pomme n'est pas celle qui
	int val = 0;
	int i = 0;
	for(i ; i < snakeSize; i++){
		if(snake[i].x == x && snake[i].y == y)
			return 1;
	}

	return val;
}

void moveSnake(){//mise à jour du déplacement du serpent
	if(frameCounter >= FPS){//si nous avons atteint le fps on fait bouger le serpent
		//bouge le serpent
		int i = 0;
		for(i = snakeSize - 1; i > 0; i--){//on parcourt le serpent dans le sens contraire sans toucher à la tête
			snake[i].x = snake[i - 1].x;
			snake[i].y = snake[i - 1].y;
		}
		//on bouge la tête maintenant
		snake[0].x += snakeDirection.x;
		snake[0].y += snakeDirection.y;
		frameCounter = 0;//on reset le counter à 0
		expandSnake = 1;//peut manger la pomme et augmenter sa taille
	}
	frameCounter++;//on increment le frameCounter
}

void drawSnake(){//dessinons le corps du serpent
	int i = 0;
	for(i ; i < snakeSize; i++){//parcourt pour dessiner le corps du serpent
		if(i == 0){//on veut dessiner la tête
			if(snake[i].x > snake[i + 1].x ){//le serpent se déplace vers la droite
				setPosAndOff(&snakeBody, snake[0].x, snake[0].y, 48, 0);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else if(snake[i].y > snake[i + 1].y){//le serpent se déplace vers le bas
				setPosAndOff(&snakeBody, snake[0].x, snake[0].y, 32, 0);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else if(snake[i].x < snake[i + 1].x){//le serpent se déplace vers la gauche
				setPosAndOff(&snakeBody, snake[0].x, snake[0].y, 16, 0);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else{//vers la droite
				setPosAndOff(&snakeBody, snake[0].x, snake[0].y, 0, 0);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}	
		}
		else if(i == snakeSize- 1){//on dessine la queue
			if(snake[i - 1].x - snake[i].x == 16 && snake[i - 1].y - snake[i].y == 0){//la queue est derrière horizontalement
				setPosAndOff(&snakeBody, snake[snakeSize - 1].x, snake[snakeSize - 1].y, 48, 32);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else if(snake[i - 1].x - snake[i].x == -16 && snake[i - 1].y - snake[i].y == 0){//la queue est devant horizontalement
				setPosAndOff(&snakeBody, snake[snakeSize - 1].x, snake[snakeSize - 1].y, 16, 32);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else if(snake[i - 1].x - snake[i].x == 0 && snake[i - 1].y - snake[i].y == 16){//la queue est derrière horizontalement
				setPosAndOff(&snakeBody, snake[snakeSize - 1].x, snake[snakeSize - 1].y, 32, 32);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
			else{
				setPosAndOff(&snakeBody, snake[snakeSize - 1].x, snake[snakeSize - 1].y, 0, 32);//choisir un sprite
				drawTexture(&snakeBody);//dessine la tête du serpent
			}
		}
		else{//dessinons le reste du corps
			//comparaison entre la queue et le dernier élément
			//les autres cas
			int x_previous = (snake[i-1].x - snake[i].x);
            int y_previous = (snake[i-1].y - snake[i].y);
            int x_next = (snake[i].x - snake[i+1].x);
            int y_next = (snake[i].y - snake[i+1].y);

			if(snake[i + 1].x == snake[i - 1].x){//même x donc corps aligné verticalemnt
				setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 0, 16);//choisir un sprite
				drawTexture(&snakeBody);//dessine le serpent
			}
			else if(snake[i + 1].y == snake[i - 1].y){//même y donc corps aligné horizontalement
				setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 16, 16);//choisir un sprite
				drawTexture(&snakeBody);//dessine le serpent
			}

            else{
                if (x_previous == -16 && y_next == 16 || y_previous == -16 && x_next == 16){
					setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 48, 16);//choisir un sprite
					drawTexture(&snakeBody);//dessine le serpent
                }
                else if( x_previous == -16 && y_next == -16 || y_previous == 16 && x_next == 16){
					setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 80, 16);//choisir un sprite
					drawTexture(&snakeBody);//dessine le serpent
                }
                else if(x_previous == 16 && y_next == 16 || y_previous == -16 && x_next == -16){
					setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 32, 16);//choisir un sprite
					drawTexture(&snakeBody);//dessine le serpent
                }
                else if(x_previous == 16 && y_next == -16 || y_previous == 16 && x_next == -16){
					setPosAndOff(&snakeBody, snake[i].x, snake[i].y, 64, 16);//choisir un sprite
					drawTexture(&snakeBody);//dessine le serpent
                }
            }
		}
	}
}

void eatFruit(){//le code lorsque le serpent mange la pomme
	int caseX, caseY;
	int iter = 0;//compteur
	if(snake[0].x == pomme.x && snake[0].y == pomme.y){//si le serpent et la pomme ont la même taille
		//ont augmente d'abord la taille du serpent
		if(snakeSize + 1 <= SNAKEMAXSIZE && expandSnake == 1){//protection pour ne pas depasser la taille maximale du tableau de serpent
			snakeSize++;//on incrémente la taille du serpent
			snake[snakeSize - 1].x = snake[snakeSize - 2].x;//le nouveau élément devenu le dernier élément recupère les infos de l'avant dernier élément
			snake[snakeSize - 1].y = snake[snakeSize - 2].y;//le nouveau élément devenu le dernier élément recupère les infos de l'avant dernier élément

			//on doit donner une nouvelle position à la pomme
			do{
				caseX = 2 + (rand() % 16);//choisit une valeur entre 2 et 17
				caseY = 2 + (rand() % 11);//choisit une valeur entre 2 et 12
				pomme.x = caseX * 16;//la nouvelle position de la pomme
				pomme.y = caseY * 16;//la nouvelle position de la pomme
				iter++;
			}while(checkFruit(pomme.x, pomme.y) && iter < MAXITERATION);//iteration pour eviter les boucles infinies
			expandSnake = 0;//pour empêche le corps du serpent de s'étendre trop de fois
			score++;//on augmente le score
		}
		//après avoir manger la pomme on la déplace pour eviter d'ajouter trop de fois la taille de l'élément
	}

}

void drawScore(){//dessiner le score du jeu
	char texteScore[16];//un score composé de 16 caractères
	sprintf(texteScore, "score: %04d", score);//on convertit le score en chaine de caractères
	FntPrint(texteScore);//on dessine le score
}

void checkGameOver(){
	//verifie si le serpent ne s'est pas mordu la queue
	int i = 1;
	for(i ; i < snakeSize; i++){//parcourt tout le corps du serpent sauf sa tête
		if(snake[0].x == snake[i].x && snake[0].y == snake[i].y){//le serpent s'est mordu la queue on arrête le jeu
			running = 0;
		}
	}
	if(snake[0].x >= 288 || snake[0].x < 32 || snake[0].y >= 208 || snake[0].y < 32){//si le serpent sort de la grille on arrête le jeu	
		running = 0;
	}
}

void initialize(void){//fonction qui initialise la console
	ResetGraph(0);//reintialise le GPU et active les interruptions

	SetDefDispEnv(&disp[0], 0, 0, 320, 240);//definit la dimension de l'écran d'affichage display area
	SetDefDispEnv(&disp[1], 0, 240, 320, 240);

	SetDefDrawEnv(&draw[0], 0, 240, 320, 240);//on definit l'aire de dessin
	SetDefDrawEnv(&draw[1], 0, 0, 320, 240);

	//specifier une couleur d'arrière plan
	setRGB0(&draw[0], 74, 117, 44);//definit une couleur d'arrière plan du drawArea
	setRGB0(&draw[1], 74, 117, 44);//definit une couleur d'arrière plan du drawArea

	//active le clear le background clear
	draw[0].isbg = 1;
	draw[1].isbg = 1;

	db = 0;//s'assurer que db commence à 0

	//initialiser le pointeur de debut primitivebuffer
	nextPrimitive = primitiveBuffer[0];//nextPrimitive pointe tout simplement vers la première adresse du tableau

	// === CHARGEMENT DES TEXTURES (haut vers bas dans la VRAM) ===
	loadTexture(snake_image_tim, &snakeBody);//on charge la texture du serpent
	//on met la position initiale de la pomme
	pomme.x = 128;
	pomme.y = 64;

	draw[0].tpage = getTPage(snakeBody.texture_mode&0x3, 0, snakeBody.texture_prect.x, snakeBody.texture_prect.y);
	draw[1].tpage = getTPage(snakeBody.texture_mode&0x3, 0, snakeBody.texture_prect.x, snakeBody.texture_prect.y);
	
	//pour appliquer les environnement
	PutDispEnv(&disp[0]);
	PutDrawEnv(&draw[0]);

	//initialiser pour les inputs du controlleurùini
	//initialiser pour les inputs du controlleurù
	InitPAD(padBuffer[0], 34, padBuffer[1], 34);
	StartPAD();//lance l'écoute des pads
	ChangeClearPAD(0);
	pad = (PADTYPE*)padBuffer[0];

	//charger les éléments relatifs à la texture
	FntLoad(960, 256);//la police
	FntOpen(40, 22, 200, 32, 0, 512);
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

	
	// === DRAW DES TEXTURES ===
	drawSnake();//on dessine le serpent
	//dessine la pomme
	setPosAndOff(&snakeBody, pomme.x, pomme.y, 0, 48);//definit le sprite et la position de la pomme
	drawTexture(&snakeBody);//dessine la pomme
	//fin du dessin de la pomme
	drawBackground();//on dessine l'arrière plan
	
	DrawOTag(orderingTable[db] + ORDERINGTABLELENGTH - 1);//on commence à dessiner l'ordering table à partir du dernier élément en ayant preciser sa taile
	FntFlush(-1);//pour le texte
	//-------------------------------------------fin du dessin des éléments ici
	//on switch le curser sur le buffer
	db = !db;//inverse le 0 en 1 et vis versa
	nextPrimitive = primitiveBuffer[db];//ici next primitive se replace au debut du tableau
}

int main(){
	
	initialize();//initialise la console
	while(running){//tant que c'est 1 on continue à exécuter le jeu
		eatFruit();//check si le serpent a mangé une pomme
		drawScore();//on affiche le score
		display();//la boucle du jeu
		moveSnake();//on déplace le serpent
		checkGameOver();//verifie si le serpent n'est pas mort
		if(pad->stat == 0){
			if(( pad->type == 0x4 ) || ( pad->type == 0x5 ) || ( pad->type == 0x7 )){
				if( !(pad->btn&PAD_UP) )            // test UP
                {
                    snakeDirection.x = 0;
					snakeDirection.y = -16;
                }
                else if( !(pad->btn&PAD_DOWN) )       // test DOWN
                {
                    snakeDirection.x = 0;
					snakeDirection.y = 16;
                }
                if( !(pad->btn&PAD_LEFT) )          // test LEFT
                {
                    snakeDirection.x = -16;
					snakeDirection.y = 0;
                }
                else if( !(pad->btn&PAD_RIGHT) )    // test RIGHT
                {
                    snakeDirection.x = 16;
					snakeDirection.y = 0;
                }
			}
		}
	}
	return 0;
}