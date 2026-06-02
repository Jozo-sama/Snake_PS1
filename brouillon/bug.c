#include <sys/types.h>//les typedef
#include <libgte.h>//inclut parce que libgpu depend de lui
#include <libgpu.h>//le header pour le gpu
#include <libcd.h>
#include <libetc.h>//fourni quelques fonctions qui controle l'affichage
#define ORDERINGTABLELENGTH 100 //une taile de 8 pour le moment

//define environment pairs and buffer counter
	DISPENV disp[2]; //display environment
	DRAWENV draw[2]; //draw environment
	int db;
	int orderingTable[2][ORDERINGTABLELENGTH];//on a besoin de 2 orderingTable pour les 2 framebuffers
	char primitiveBuffer[2][32768];//2 tableaux de primitives buffer à cause du double buffer
	char *nextPrimitive;//pointe vers la prochaine primitive et ou elle doit être écrite
	POLY_FT4 *bg;//l'arrière plan

	extern u_long tim_my_image[];//mon tableau pour les textures
	extern u_long body_bl_tim[];
    extern u_long body_br_tim[];
    extern u_long body_horizontal_tim[];
    extern u_long body_tl_tim[];
    extern u_long body_tr_tim[];
    extern u_long body_vertical_tim[];
    extern u_long head_down_tim[];
    extern u_long head_left_tim[];
    extern u_long head_right_tim[];
    extern u_long head_up_tim[];
    extern u_long tail_down_tim[];
    extern u_long tail_left_tim[];
    extern u_long tail_right_tim[];
    extern u_long tail_up_tim[];
    extern u_long pomme_tim[];
	struct Texture body_bl, body_br, body_tl, body_tr, body_horizontal, body_vertical, pomme;//on cree une texture de type carte
	struct Texture head_down, head_up, head_left, head_right, tail_left, tail_right, tail_down, tail_up;
	
	struct Texture{//represente une texture qui sera utilisé pour dessiner un objet
		SPRT *texture;//représente la primitive d'une texture
		TIM_IMAGE image;
		int texture_mode;
		int texture_uoffs, texture_voffs;
		RECT texture_prect, texture_crect;
		int pos_x, pos_y, width, height;
		u_short tPage;//la valeur de la Tpage
		u_short clut;//la valeur clut de la texture
	};
	//typedef struct Texture Texture;

	struct Texture snake[2];//le snake se compose de 3 éléments

void drawTexture(struct Texture *texture){//fonction permettant de dessiner n'importe quelle texture
	DR_TPAGE *tpage;//une dr_tpage
	texture->texture = (SPRT*)nextPrimitive;
	setSprt(texture->texture);//on initialise la primitive
	setXY0(texture->texture, texture->pos_x, texture->pos_y);//on fixe la position
	setWH(texture->texture, texture->width, texture->height);//on fixe la dimension
	setUV0(texture->texture, texture->texture_uoffs, texture->texture_voffs);//on fixe la position de la texture à prendre par rapport au sprite
	setClut(texture->texture, texture->texture_crect.x, texture->texture_crect.y);//la position de la couleur de la palette
	setRGB0(texture->texture, 128, 128, 128);//mettre une couleur
	texture->texture->clut = texture->clut;//on definit le clut
	//addPrim(orderingTable[db], texture->texture);//ajouter à l'
	addPrim(orderingTable[db], texture->texture); // sprite par dessus
	nextPrimitive += sizeof(SPRT);

	tpage = (DR_TPAGE*)nextPrimitive;//se place juste en dessous de la primitive
	setDrawTPage(tpage, 0, 1, texture->tPage);
	//addPrim(texture->texture,tpage);//ajoute à l'orderingTable
	nextPrimitive += sizeof(DR_TPAGE);//maintenant on pointe réelement vers la prochaine primitive
    
    
	addPrim(tpage, texture->texture);   // lier la tpage à la texture
}

void loadTexture(u_long *timFile, struct Texture *texture){

	OpenTIM(timFile);//on ouvre le fichier 
	ReadTIM(&texture->image);//on charge les informations de la texture dans le TIM_IMAGE

	//charge les données des pixel dans le framebuffer
	LoadImage(texture->image.prect, (u_long*)texture->image.paddr);
	DrawSync(0);//on attend que le gpu finisse de dessiner

	//charge aussi les données du clut dans le framebuffer
	if(texture->image.mode & 0x8){
		//LoadImage(texture->image.crect, (u_long*)texture->image.caddr);
		texture->clut = getClut(texture->image.crect->x, texture->image.crect->y);//on charge le clut
		DrawSync(0);//on attend encore qu'il finisse de dessiner le clut
	}

	//copy the tim coordonates
	texture->texture_prect = *texture->image.prect;
	texture->texture_crect = *texture->image.crect;
	texture->texture_mode = texture->image.mode;
	// Calculate U,V offset for TIMs that are not page aligned
	texture->texture_uoffs = (texture->texture_prect.x%64)<<(2-(texture->texture_mode&0x3));
	texture->texture_voffs = (texture->texture_prect.y&0xff);

	//chargeons les valeurs pour la tPage
	texture->tPage = getTPage(texture->texture_mode&0x3, 0, texture->texture_prect.x, texture->texture_prect.y);
}

void setTexturePositionAndDimension(struct Texture *texture, int x, int y, int w, int h){//permet de specifier la position ainsi que la dimension d'une texture
	texture->width = w;
	texture->height = h;
	texture->pos_x = x;
	texture->pos_y = y;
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
    loadTexture(head_right_tim,&snake[0]);
	setTexturePositionAndDimension(&snake[0], 64, 64, 16, 16);
	//loadTexture(tail_left_tim, &snake[1]);
	
	//pour appliquer les environnement
	PutDispEnv(&disp[0]);
	PutDrawEnv(&draw[0]);

	//initialiser pour les inputs du controlleurùini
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
	drawTexture(&snake[0]);
	//drawTexture(&snake[1]);
	drawBackground();
	
	DrawOTag(orderingTable[db] + ORDERINGTABLELENGTH - 1);//on commence à dessiner l'ordering table à partir du dernier élément en ayant preciser sa taile

	//-------------------------------------------fin du dessin des éléments ici
	//on switch le curser sur le buffer
	db = !db;//inverse le 0 en 1 et vis versa
	nextPrimitive = primitiveBuffer[db];//ici next primitive se replace au debut du tableau
}

int main(){
	
	initialize();//initialise la console
	while(1){
		display();//la boucle du jeu
	}
	return 0;
}