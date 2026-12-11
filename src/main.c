//  gcc main.c -o game -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./game

#include <raylib.h>
#include <rlgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <raymath.h>
#include <math.h>
#include <string.h>

int puntuacion = 0;
int casa = 0;
int game_over = 0;
int salir = 0;
int caraReac = -1;
int verDialogo = 1;

float velocidadCamara = 0.03f;

//Iluminacion
Vector3 posLamp = { 0.0f, 1.35f, 2.75f };
Vector3 dirLampara = { 0.0f, -1.0f, 0.08f };

float yaw = 0.0f;
float pitch = 0.0f;
float distanciaCamara = 4.0f;

int vent[] = {800,450};

float esCart = 0.045f;

float ang_c[] = {33.33f,1.0f,0.0f,0.0f};

typedef struct tObj
{
    Vector3 posI;
    Vector3 posF;
    Vector3 posAct;

    Vector3 rotI;
    Vector3 rotF;
    Vector3 rotAct;

    Vector3 escI;
    Vector3 escF;
    Vector3 escAct;

    float tiem;
    float dur;

    int act;
} tObj;

//Variables de la mano
typedef struct Mano{
    Model* carta;
    int val;
    int valB;
    int esAs;
    tObj trans;
    struct Mano* sig;
} Mano;

Mano* maso = NULL;
Mano* mJug = NULL;
Mano* mDeal = NULL;

int dic[] = {2,3,4,5,6,7,8,9,10,10,10,10,11};

//Variables para el rostro
typedef struct ady
{
    struct nodo *a;
    struct ady *sig;
} ady;

typedef struct nodo
{
    Vector3 posAct;
    Vector3 posI;
    Vector3 posF;
    Vector3 normal;
    Vector2 uv;
    struct nodo *sig;
    struct ady *lay;
    char nombre[];
} nodo;

typedef struct triangulo
{
    nodo *v1;
    nodo *v2;
    nodo *v3;
    Vector3 normal;
    struct triangulo *sig;
} tri;

//Control de animación de rostro
nodo *micara[4] = { NULL };
tri *polycara[4] = { NULL };
Texture2D texRostro = { 0 };

int caraAct = 0;
int caraDest = 0;
int animCara = 0;
float rotCara = 0.0f;
float alphaAct = 1.0f;
float alphaDest = 0.0f;
float tiemExp = 0.0f;
float durExp = 0.0f;

// Posición y escala del rostro dentro de la escena
tObj transRostro;
Vector3 posroI = {-1.2f, -0.2f, -7.8f};
Vector3 posro = {-1.2f, -0.2f, 2.8f};
Vector3 posroF = {0.0f, -0.2f, 1.8f};
Vector3 escros = {0.65f,0.65f,0.65f};

//Control de animación de cartas
float tiemTras = 0.0f;
float durTras = 3.0f;

Model CreateCardModel(Model source, int cardIndex, Vector3 op);
void UnloadCardModel(Model *card);
void inputs(Camera3D *camara, Vector3 mas_pos, Vector3 man_jug, Vector3 man_deal);
int genMan(Mano** destino, int* puntos, Vector3 posO, Vector3 posD);
int ContCar(Mano* lista);
int AgCar(Mano** lista, Model* carta, int val);
Mano* NodMano(Model* carta, int val);
void LiberarLista(Mano** lista);
void ajustarAses(Mano* mano, int* puntos);
void ambiente(void);

void dibujarControles(void);

//Prototipos de funciones para el rostro
nodo *crearNodo(float x, float y, float z, const char *nombre);
nodo *buscarNodo(nodo *lista, const char *nombre);
ady *agregarAdyacencia(ady *lista, nodo *destino);
nodo *cargarRostro(const char *archivo);
void libAdy(ady *lista);
void liberarRostro(nodo *cara);
int esCon(nodo *origen, nodo *destino);
tri *genTriCara(nodo *cara);
void libTri(tri *lista);
void caraCalUV(nodo *cara);
void caraRecalNor(nodo *cara, tri *tris);
void dibujarRostro(nodo *cara, tri *tris, Texture2D textura, float alpha);
int cambEx(int nuevoIndice, float duracion);
void actExpresion(float dt);
void reacExpr(int indice);
void evaPunt(void);
void mostrarDialogo(float dt);

//Funciones para animación
void iniciarAnim(tObj *t, Vector3 pI, Vector3 pF, Vector3 rI, Vector3 rF, Vector3 eI, Vector3 eF, float duracion);
void actAnim(tObj *t, float dt);
void actrManoAnim(Mano *lista, float dt);
void dibCartAnim(Mano *nodo);

int main(int argc, char const *argv[])
{
    InitWindow(vent[0], vent[1], "21 Black Roulette");
    SetTargetFPS(60);

    Image im_esc = LoadImage("../assets/escenario.png");

    if (im_esc.data == NULL)
    {
        printf("Error: No se pudo cargar escenario.png\n");
        CloseWindow();
        return 1;
    }

    Texture2D tx_esc = LoadTextureFromImage(im_esc);
    UnloadImage(im_esc);

    if (tx_esc.id == 0)
    {
        printf("Error: No se pudo crear la textura\n");
        CloseWindow();
        return 1;
    }

    Vector3 mesp = {0.0,-2.0,3.0};
    Model mes_mod = LoadModel("../assets/blackjack_table.glb");

    if (mes_mod.meshCount == 0)
    {
        printf("Error al cargar el modelo\n");
        CloseWindow();
        return 1;
    }

    // Cargar el rostro
    micara[0] = cargarRostro("../assets/micara.txt");
    micara[1] = cargarRostro("../assets/micara2.txt");
    micara[2] = cargarRostro("../assets/micara3.txt");
    micara[3] = cargarRostro("../assets/micara4.txt");

    //if (FileExists("../assets/rostro_tex.png"))
    //texRostro = LoadTexture("../assets/rostro_tex.png");

    for (int i = 0; i < 4; i++)
    {
        if (micara[i] != NULL)
        {
            polycara[i] = genTriCara(micara[i]);
            caraCalUV(micara[i]);
            caraRecalNor(micara[i], polycara[i]);
        }   
    }

    Vector3 man_jug = {(mesp.x), (mesp.y+1.14f), (mesp.z+0.40f)};

    Vector3 man_deal = {(mesp.x-0.35f), (mesp.y+1.14f), (mesp.z-0.40f)};

    Vector3 mas_pos = {man_deal.x+(0.98f),man_deal.y+(0.095f),man_deal.z-(0.25f)};

    Model cartas = LoadModel("../assets/playing_cards.glb");

    if (cartas.meshCount == 0)
    {
        printf("Error al cargar el modelo\n");
        CloseWindow();
        return 1;
    }

    int p = 0;

    for (int i = 0; i < 55; i++)
    {
        // Excluir comodines
        if (i == 13 || i == 27 || i == 41)
        {
            p = 0;
            continue;
        }

        Model* carAux = malloc(sizeof(Model));

        if (carAux == NULL)
            continue;

        *carAux = CreateCardModel(cartas, i, man_jug);

        if (carAux->meshCount == 0)
        {
            printf("Error al crear carta %d\n", i);
            free(carAux);
            continue;
        }

        if (AgCar(&maso, carAux, dic[p]) != 0)
        {
            UnloadCardModel(carAux);
            free(carAux);
            printf("Error al agregar carta %d\n", i);
        }

        p++;
    }

    Camera3D camara = { 0 };

    camara.target = (Vector3){ 0.0f, -1.0f, 4.0f };
    camara.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camara.fovy = 50.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    // Posición inicial
    yaw = 0.0f;
    pitch = 0.0f;
    distanciaCamara = 4.0f;

    camara.position = (Vector3){ 0.0f, 0.0f, distanciaCamara };

    while (!WindowShouldClose() && !salir) {
        if (!game_over)
        {
            if (puntuacion > 21) game_over = 1;
            while (ContCar(mDeal) < 2 && maso != NULL)
            {
                puts("MANO DEALER:");
                genMan(&mDeal, &casa, mas_pos, man_deal);
            }
            while (ContCar(mJug) < 2 && maso != NULL)
            {
                puts("MANO JUGADOR:");
                genMan(&mJug, &puntuacion, mas_pos, man_jug);
            }
        }
        
        inputs(&camara, mas_pos, man_jug, man_deal);

        //Animación de cartas
        float dt = GetFrameTime();
        actrManoAnim(mDeal, dt);
        actrManoAnim(mJug, dt);
        actExpresion(dt);
        evaPunt();

        // Animación inicial del rostro
        if (tiemTras < durTras)
        {
            tiemTras += GetFrameTime();

            // Limitar el prog entre 0 y 1
            float t = tiemTras / durTras;

            if (t > 1.0f)
            {
                t = 1.0f;
            }

            // Suavizar el movimiento
            float suav = t * t * (3.0f - 2.0f * t);

            // Interpolar entre la posición inicial y final
            posro = Vector3Lerp(posroI, posroF, suav);
        }

        BeginDrawing();
            
            ClearBackground((Color){ 5, 5, 8, 255 });

            BeginMode3D(camara);

                ambiente();

                // Dibujar rostro
                if (micara[caraAct] != NULL)
                {
                    rlPushMatrix();
                        rlTranslatef(posro.x, posro.y, posro.z);
                        rlRotatef(rotCara, 0.0f, 1.0f, 0.0f);
                        rlScalef(escros.x, escros.y, escros.z);

                        dibujarRostro(micara[caraAct], polycara[caraAct], texRostro, alphaAct);

                        if (animCara && micara[caraDest] != NULL)
                        {
                            rlPushMatrix();
                                rlRotatef(180.0f, 0.0f, 1.0f, 0.0f);
                                dibujarRostro(micara[caraDest], polycara[caraDest], texRostro, alphaDest);
                            rlPopMatrix();
                        }
                    rlPopMatrix();
                }

                //Dibuja la mesa
                DrawModel(mes_mod,mesp,1.0f,WHITE);

                //Dibuja el maso
                if(maso!=NULL)
                {
                    rlPushMatrix();

                        rlTranslatef(mas_pos.x,mas_pos.y,mas_pos.z);
                        rlRotatef(180.0f, 0.0f, 0.0f, 1.0f);
                        rlRotatef(104.99f, 0.0f, 1.0f, 0.0f);

                        DrawModel(*maso->carta, (Vector3){0, 0, 0}, esCart, WHITE);

                    rlPopMatrix();
                }

                Mano* aux = mDeal;
                while(aux != NULL)
                {
                    dibCartAnim(aux);
                    aux = aux->sig;
                }

                aux = mJug;
                while(aux != NULL)
                {
                    dibCartAnim(aux);
                    aux = aux->sig;
                }

            EndMode3D();

            mostrarDialogo(dt);
            dibujarControles();

            DrawText(TextFormat("Puntuacion: %d", puntuacion), 20, 20, 20, RAYWHITE);
            DrawText(TextFormat("Casa: %d", casa), 20, 50, 20, RED);
            if (game_over)
            {
                if ((puntuacion > casa && puntuacion <= 21) || (casa > 21 && puntuacion < 21))
                {
                    DrawText("GANASTE - Presiona R para reiniciar", 190, 200, 22, GREEN);
                }
                else
                {
                    DrawText("GAME OVER - Presiona R para reiniciar", 190, 200, 22, RED);
                }
            }

        EndDrawing();
        ang_c[0]++;
    }

    UnloadTexture(tx_esc);

    // Liberar las cartas de cada lista
    LiberarLista(&maso);
    LiberarLista(&mJug);
    LiberarLista(&mDeal);

    // Liberar modelos originales
    UnloadModel(cartas);
    UnloadModel(mes_mod);

    if (texRostro.id != 0) UnloadTexture(texRostro);
    for (int i = 0; i < 4; i++)
    {
        libTri(polycara[i]);
        polycara[i] = NULL;
        liberarRostro(micara[i]);
        micara[i] = NULL;
    }

    CloseWindow();
    return 0;
}

//Obtener modelos individuales de las maso
Model CreateCardModel(Model source, int cardIndex, Vector3 op)
{
    Model card = { 0 };

    if (cardIndex < 0 || cardIndex >= 55) return card;

    int surface = cardIndex * 2;
    int outline = surface + 1;

    if (outline >= source.meshCount) return card;

    card.meshes = calloc(2, sizeof(Mesh));
    card.materials = malloc(2 * sizeof(Material));
    card.meshMaterial = malloc(2 * sizeof(int));

    if (!card.meshes || !card.materials || !card.meshMaterial)
    {
        free(card.meshes);
        free(card.materials);
        free(card.meshMaterial);
        return (Model){ 0 };
    }

    Vector3 center = {
        (cardIndex % 14) * 3.0f,
        0.0f,
        (cardIndex / 14) * 4.0f
    };

    // Copiar las dos mallas
    card.meshes[0] = source.meshes[surface];
    card.meshes[1] = source.meshes[outline];

    // Copiar y centrar los vértices
    for (int m = 0; m < 2; m++)
    {
        Mesh *mesh = &card.meshes[m];
        Mesh original = source.meshes[m == 0 ? surface : outline];

        mesh->vertices = malloc(original.vertexCount * 3 * sizeof(float));

        if (!mesh->vertices)
        {
            free(card.meshes[0].vertices);
            free(card.meshes[1].vertices);
            free(card.meshes);
            free(card.materials);
            free(card.meshMaterial);
            return (Model){ 0 };
        }

        for (int i = 0; i < original.vertexCount; i++)
        {
            mesh->vertices[i*3 + 0] = original.vertices[i*3 + 0] - center.x;
            mesh->vertices[i*3 + 1] = original.vertices[i*3 + 1] - center.y;
            mesh->vertices[i*3 + 2] = original.vertices[i*3 + 2] - center.z;
        }

        mesh->vaoId = 0;
        mesh->vboId = NULL;
    }

    for (int m = 0; m < 2; m++)
    {
        Mesh* mesh = &card.meshes[m];

        UploadMesh(mesh, false);
    }

    // Materiales
    int matSurface = source.meshMaterial[surface];
    int matOutline = source.meshMaterial[outline];

    card.materials[0] = source.materials[matSurface];
    card.materials[1] = source.materials[matOutline];

    card.meshMaterial[0] = 0;
    card.meshMaterial[1] = 1;

    card.meshCount = 2;
    card.materialCount = 2;
    card.transform = MatrixIdentity();

    return card;
}

//Liberar memoria de las mallas
void UnloadCardModel(Model *card)
{
    if (card == NULL || card->meshes == NULL)
        return;

    for (int i = 0; i < card->meshCount; i++)
    {
        UnloadMesh(card->meshes[i]);
    }

    free(card->meshes);
    free(card->materials);
    free(card->meshMaterial);

    *card = (Model){ 0 };
}

int genMan(Mano** destino, int* puntos, Vector3 posO, Vector3 posD)
{
    int disp = ContCar(maso);

    if (disp <= 0)
    {
        printf("No quedan cartas disponibles\n");
        return -1;
    }

    // Seleccionar una carta aleatoria
    int numero = rand() % disp;

    Mano* actual = maso;
    Mano* anterior = NULL;

    // Buscar la carta seleccionada
    for (int i = 0; i < numero; i++)
    {
        anterior = actual;
        actual = actual->sig;
    }

    printf("Carta seleccionada: %d\n", numero);
    printf("Valor: %d\n", actual->val);

    // Retirar la carta del mazo
    if (anterior == NULL)
    {
        maso = actual->sig;
    }
    else
    {
        anterior->sig = actual->sig;
    }

    Model* carta = actual->carta;
    int valor = actual->val;

    free(actual);

    // Agregar la carta a la mano correspondiente
    if (AgCar(destino, carta, valor) != 0)
    {
        printf("Error al agregar la carta\n");
        return -1;
    }

    Mano* ultima = *destino;
    int indiceEnMano = 0;
    while (ultima->sig != NULL)
    {
        ultima = ultima->sig;
        indiceEnMano++;
    }

    Vector3 posF = {posD.x + (0.075f * indiceEnMano), posD.y, posD.z};
    Vector3 rotI = { 0.0f, 104.99f, 180.0f };
    Vector3 rotF   = { 0.0f, 0.0f, 0.0f };
    Vector3 escNor  = { esCart, esCart, esCart };

    iniciarAnim(&ultima->trans, posO, posF, rotI, rotF, escNor, escNor, 0.45f);

    // Actualizar puntuación
    *puntos += valor;
    ajustarAses(*destino, puntos);

    return 0;
}

void inputs(Camera3D *camara, Vector3 mas_pos, Vector3 man_jug, Vector3 man_deal)
{
    // Reiniciar partida
    if (IsKeyPressed(KEY_R))
    {
        verDialogo = 1;
        caraReac = -1;
        reacExpr(0);

        // Regresar cartas del jugador al mazo
        while (mJug != NULL)
        {
            Mano* aux = mJug;
            mJug = mJug->sig;

            aux->val = aux->valB;

            aux->sig = maso;
            maso = aux;
        }

        // Regresar cartas de la casa al mazo
        while (mDeal != NULL)
        {
            Mano* aux = mDeal;
            mDeal = mDeal->sig;

            aux->val = aux->valB;

            aux->sig = maso;
            maso = aux;
        }

        casa = 0;
        puntuacion = 0;
        game_over = 0;
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        salir = 1;
    }

    if (IsKeyPressed(KEY_E))
    {
        verDialogo = 0;
    }

    // La casa juega hasta alcanzar 17 puntos
    if (IsKeyPressed(KEY_T) && game_over == 0)
    {
        while (casa < 17 && casa <= 21 && maso != NULL)
        {
            if (genMan(&mDeal, &casa, mas_pos, man_deal) != 0)
                break;
        }

        game_over = 1;
    }

    // El jugador pide una carta
    if (IsKeyPressed(KEY_SPACE) && game_over == 0 && maso != NULL)
    {
        if (genMan(&mJug, &puntuacion, mas_pos, man_jug) == 0)
        {
            if (puntuacion > 21)
                game_over = 1;
        }
    }

    // Movimiento de cámara
    if (IsKeyDown(KEY_LEFT))
        yaw -= velocidadCamara;

    if (IsKeyDown(KEY_RIGHT))
        yaw += velocidadCamara;

    if (IsKeyDown(KEY_UP))
        pitch += velocidadCamara;

    if (IsKeyDown(KEY_DOWN))
        pitch -= velocidadCamara;

    if (pitch > 1.4f) pitch = 1.4f;
    if (pitch < -1.4f) pitch = -1.4f;

    Vector3 direccion = {
        sinf(yaw) * cosf(pitch),
        sinf(pitch),
        -cosf(yaw) * cosf(pitch)
    };

    camara->target = Vector3Add(
        camara->position,
        Vector3Scale(direccion, distanciaCamara)
    );
}

int AgCar(Mano** mano, Model* carta, int val)
{
    if (mano == NULL || carta == NULL)
        return -1;

    Mano* nCar = NodMano(carta, val);

    if (nCar == NULL)
        return -1;

    if (*mano == NULL)
    {
        *mano = nCar;
        return 0;
    }

    Mano* aux = *mano;

    while (aux->sig != NULL)
        aux = aux->sig;

    aux->sig = nCar;

    return 0;
}

Mano* NodMano(Model* carta, int val)
{
    Mano* nod = malloc(sizeof(Mano));

    if (nod == NULL)
        return NULL;

    nod->carta = carta;
    nod->val = val;
    nod->valB = val;
    nod->esAs = (val == 11);
    nod->sig = NULL;

    return nod;
}

void ajustarAses(Mano* mano, int* puntos)
{
    Mano* aux = mano;

    while (*puntos > 21 && aux != NULL)
    {
        if (aux->esAs && aux->val == 11)
        {
            aux->val = 1;
            *puntos -= 10;
        }

        aux = aux->sig;
    }
}

void EntCar(Mano** mano, int n)
{
    if (mano == NULL || maso == NULL || n < 0)
        return;

    // Buscar la carta en el mazo
    Mano* actual = maso;
    Mano* anterior = NULL;

    for (int i = 0; i < n && actual != NULL; i++)
    {
        anterior = actual;
        actual = actual->sig;
    }

    // La posición no existe
    if (actual == NULL)
        return;

    // Desconectar la carta del mazo
    if (anterior == NULL)
        maso = actual->sig;
    else
        anterior->sig = actual->sig;

    actual->sig = NULL;

    // Insertar la carta al final de la mano
    if (*mano == NULL)
    {
        *mano = actual;
    }
    else
    {
        Mano* aux = *mano;

        while (aux->sig != NULL)
            aux = aux->sig;

        aux->sig = actual;
    }
}

int ContCar(Mano* lista)
{
    int disp = 0;

    while (lista != NULL)
    {
        disp++;
        lista = lista->sig;
    }

    return disp;
}
void LiberarLista(Mano** lista)
{
    if (lista == NULL)
        return;

    while (*lista != NULL)
    {
        Mano* aux = *lista;
        *lista = aux->sig;

        UnloadCardModel(aux->carta);
        free(aux->carta);
        free(aux);
    }
}

void dibujarRostro(nodo *cara, tri *tris, Texture2D textura, float alpha)
{
    if (cara == NULL || alpha <= 0.01f) return;

    unsigned char aByte = (unsigned char)(255.0f * alpha);

    Vector3 haciaLampara = Vector3Subtract(posLamp, posro);
    float dist = Vector3Length(haciaLampara);
    Vector3 dirLuz = (dist > 0.001f) ? Vector3Scale(haciaLampara, 1.0f / dist) : (Vector3){ 0.0f, 1.0f, 0.0f };

    // 1. Malla cerrada con normales unitarias y textura UV
    if (tris != NULL)
    {
        rlPushMatrix();
            rlScalef(0.995f, 0.995f, 0.995f);
            rlSetTexture(textura.id);
            rlBegin(RL_TRIANGLES);
                for (tri *t = tris; t != NULL; t = t->sig)
                {
                    nodo *verts[3] = { t->v1, t->v2, t->v3 };
                    for (int i = 0; i < 3; i++)
                    {
                        nodo *v = verts[i];
                        float diff = Vector3DotProduct(v->normal, dirLuz);
                        if (diff < 0.0f) diff = 0.0f;
                        float luz = 0.35f + 0.65f * diff;

                        unsigned char c = (unsigned char)(255.0f * luz);
                        rlColor4ub(c, c, c, aByte);
                        rlNormal3f(v->normal.x, v->normal.y, v->normal.z);
                        rlTexCoord2f(v->uv.x, v->uv.y);
                        rlVertex3f(v->posAct.x, v->posAct.y, v->posAct.z);
                    }
                }
            rlEnd();
            rlSetTexture(0);
        rlPopMatrix();
    }

    nodo *aux = cara;
    ady *con;

    rlSetLineWidth(1.0f);
    rlBegin(RL_LINES);
        rlColor4f(0.0f, 0.0f, 0.0f, alpha);

        while (aux != NULL)
        {
            con = aux->lay;
            while (con != NULL)
            {
                rlVertex3f(aux->posAct.x, aux->posAct.y, aux->posAct.z);
                rlVertex3f(con->a->posAct.x, con->a->posAct.y, con->a->posAct.z);
                con = con->sig;
            }
            aux = aux->sig;
        }
    rlEnd();
}

// Crear un nodo del rostro
nodo *crearNodo(float x, float y, float z, const char *nombre)
{
    nodo *nuevo = malloc(sizeof(nodo) + strlen(nombre) + 1);

    if (nuevo == NULL)
        return NULL;

    Vector3 pos = { x, y, z };
    nuevo->posAct = pos;
    nuevo->posI = pos;
    nuevo->posF = pos;
    nuevo->normal = (Vector3){ 0.0f, 0.0f, 1.0f };
    nuevo->uv = (Vector2){ 0.0f, 0.0f };

    strcpy(nuevo->nombre, nombre);

    nuevo->sig = NULL;
    nuevo->lay = NULL;

    return nuevo;
}

// Buscar un nodo por su identificador
nodo *buscarNodo(nodo *lista, const char *nombre)
{
    while (lista != NULL)
    {
        if (strcmp(lista->nombre, nombre) == 0)
            return lista;

        lista = lista->sig;
    }

    return NULL;
}

// Agregar una conexión entre dos vértices
ady *agregarAdyacencia(ady *lista, nodo *destino)
{
    ady *nuevo = malloc(sizeof(ady));

    if (nuevo == NULL)
        return lista;

    nuevo->a = destino;
    nuevo->sig = NULL;

    if (lista == NULL)
        return nuevo;

    ady *aux = lista;

    while (aux->sig != NULL)
        aux = aux->sig;

    aux->sig = nuevo;

    return lista;
}

// Cargar el rostro desde el archivo
nodo *cargarRostro(const char *archivo)
{
    FILE *f = fopen(archivo, "r");

    if (f == NULL)
    {
        printf("Error: No se pudo abrir %s\n", archivo);
        return NULL;
    }

    int cantidadVertices;

    if (fscanf(f, "%d", &cantidadVertices) != 1 ||
        cantidadVertices <= 0)
    {
        printf("Error al leer la cantidad de vertices\n");
        fclose(f);
        return NULL;
    }

    nodo *cara = NULL;
    nodo *ultimo = NULL;

    // Cargar vértices
    for (int i = 0; i < cantidadVertices; i++)
    {
        int id;
        float x, y, z;
        char nombre[20];

        if (fscanf(f, "%d %f %f %f", &id, &x, &y, &z) != 4)
        {
            printf("Error leyendo el vertice %d\n", i);
            liberarRostro(cara);
            fclose(f);
            return NULL;
        }

        snprintf(nombre, sizeof(nombre), "p%d", id);

        // Mantener las escalas del programa original
        nodo *nuevo = crearNodo(
            x * 1.9f,
            y * 1.3f,
            -z * 0.9f,
            nombre
        );

        if (nuevo == NULL)
        {
            liberarRostro(cara);
            fclose(f);
            return NULL;
        }

        if (cara == NULL)
            cara = nuevo;
        else
            ultimo->sig = nuevo;

        ultimo = nuevo;
    }

    int cantidadAristas;

    if (fscanf(f, "%d", &cantidadAristas) != 1 ||
        cantidadAristas < 0)
    {
        printf("Error al leer la cantidad de aristas\n");
        liberarRostro(cara);
        fclose(f);
        return NULL;
    }

    // Cargar cones
    for (int i = 0; i < cantidadAristas; i++)
    {
        int origen, destino;
        char nomOrigen[20];
        char nomDestino[20];

        if (fscanf(f, "%d %d", &origen, &destino) != 2)
        {
            printf("Error leyendo la arista %d\n", i);
            liberarRostro(cara);
            fclose(f);
            return NULL;
        }

        snprintf(nomOrigen, sizeof(nomOrigen), "p%d", origen);
        snprintf(nomDestino, sizeof(nomDestino), "p%d", destino);

        nodo *nOrigen = buscarNodo(cara, nomOrigen);
        nodo *nDestino = buscarNodo(cara, nomDestino);

        if (nOrigen != NULL && nDestino != NULL)
        {
            nOrigen->lay = agregarAdyacencia(
                nOrigen->lay,
                nDestino
            );
        }
    }

    fclose(f);

    printf("Rostro cargado correctamente\n");
    printf("Vertices: %d\n", cantidadVertices);
    printf("Aristas: %d\n", cantidadAristas);

    return cara;
}

void libAdy(ady *lista)
{
    while (lista != NULL)
    {
        ady *aux = lista;
        lista = lista->sig;
        free(aux);
    }
}

void liberarRostro(nodo *cara)
{
    while (cara != NULL)
    {
        nodo *aux = cara;

        cara = cara->sig;

        libAdy(aux->lay);

        free(aux);
    }
}

//Control de animaciones
void iniciarAnim(tObj *t, Vector3 pI, Vector3 pF, Vector3 rI, Vector3 rF, Vector3 eI, Vector3 eF, float duracion)
{
    if (t == NULL) return;

    t->posI = pI;
    t->posF = pF;
    t->posAct = pI;

    t->rotI = rI;
    t->rotF = rF;
    t->rotAct = rI;

    t->escI = eI;
    t->escF = eF;
    t->escAct = eI;

    t->tiem = 0.0f;
    t->dur = (duracion > 0.0f) ? duracion : 0.001f;
    t->act = 1;
}

void actAnim(tObj *t, float dt)
{
    if (t == NULL || !t->act) return;

    t->tiem += dt;
    float prog = t->tiem / t->dur;

    if (prog >= 1.0f)
    {
        prog = 1.0f;
        t->act = 0; //Finaliza animación
    }

    float suav = prog * prog * (3.0f - 2.0f * prog);

    t->posAct = Vector3Lerp(t->posI, t->posF, suav);
    t->posAct.y += sinf(prog * PI) * 0.12f;
    t->rotAct = Vector3Lerp(t->rotI, t->rotF, suav);
    t->escAct = Vector3Lerp(t->escI, t->escF, suav);
}

void actrManoAnim(Mano *lista, float dt)
{
    while (lista != NULL)
    {
        actAnim(&lista->trans, dt);
        lista = lista->sig;
    }
}

void dibCartAnim(Mano *nodo)
{
    if (nodo == NULL || nodo->carta == NULL) return;

    tObj *t = &nodo->trans;

    rlPushMatrix();
        rlTranslatef(t->posAct.x, t->posAct.y, t->posAct.z);

        rlRotatef(t->rotAct.y, 0.0f, 1.0f, 0.0f);
        rlRotatef(t->rotAct.x, 1.0f, 0.0f, 0.0f);
        rlRotatef(t->rotAct.z, 0.0f, 0.0f, 1.0f);

        rlScalef(t->escAct.x, t->escAct.y, t->escAct.z);

        DrawModel(*nodo->carta, (Vector3){0.0f, 0.0f, 0.0f}, 1.0f, WHITE);
    rlPopMatrix();
}

//Animar rostro
int cambEx(int nuevoIndice, float duracion)
{
    if (nuevoIndice < 0 || nuevoIndice >= 4) return -1;
    if (micara[caraAct] == NULL || micara[nuevoIndice] == NULL) return -1;
    if (nuevoIndice == caraAct || animCara) return 0;

    for (nodo *n = micara[caraAct]; n != NULL; n = n->sig)
    {
        nodo *dest = buscarNodo(micara[nuevoIndice], n->nombre);
        n->posF = (dest != NULL) ? dest->posI : n->posI;
    }

    for (nodo *d = micara[nuevoIndice]; d != NULL; d = d->sig)
    {
        nodo *orig = buscarNodo(micara[caraAct], d->nombre);
        d->posF = (orig != NULL) ? orig->posI : d->posI;
        d->posAct = d->posF;
    }
    caraRecalNor(micara[nuevoIndice], polycara[nuevoIndice]);

    caraDest = nuevoIndice;
    tiemExp = 0.0f;
    durExp = (duracion > 0.0f) ? duracion : 0.001f;
    rotCara = 0.0f;
    alphaAct = 1.0f;
    alphaDest = 0.0f;
    animCara = 1;

    return 0;
}

void actExpresion(float dt)
{
    if (!animCara || micara[caraAct] == NULL || micara[caraDest] == NULL) return;

    tiemExp += dt;
    float t = tiemExp / durExp;
    if (t > 1.0f) t = 1.0f;

    float suav = t * t * (3.0f - 2.0f * t);

    rotCara = 180.0f * suav;

    float factorDeform = (suav <= 0.5f) ? (suav * 2.0f) : ((1.0f - suav) * 2.0f);
    float suavDeform = factorDeform * factorDeform * (3.0f - 2.0f * factorDeform);

    for (nodo *n = micara[caraAct]; n != NULL; n = n->sig)
    {
        n->posAct = Vector3Lerp(n->posI, n->posF, suavDeform);
    }
    caraRecalNor(micara[caraAct], polycara[caraAct]);

    if (suav <= 0.5f)
    {
        float f = 1.0f - (suav * 2.0f);
        alphaAct = f * f * (3.0f - 2.0f * f);
        alphaDest = 0.0f;
    }
    else
    {
        float f = (suav - 0.5f) * 2.0f;
        float suavAjuste = f * f * (3.0f - 2.0f * f);

        alphaAct = 0.0f;
        alphaDest = suavAjuste;

        for (nodo *d = micara[caraDest]; d != NULL; d = d->sig)
        {
            d->posAct = Vector3Lerp(d->posF, d->posI, suavAjuste);
        }
        caraRecalNor(micara[caraDest], polycara[caraDest]);
    }

    if (t >= 1.0f)
    {
        for (nodo *n = micara[caraAct]; n != NULL; n = n->sig)
            n->posAct = n->posI;
        caraRecalNor(micara[caraAct], polycara[caraAct]);

        for (nodo *d = micara[caraDest]; d != NULL; d = d->sig)
            d->posAct = d->posI;
        caraRecalNor(micara[caraDest], polycara[caraDest]);

        caraAct = caraDest;
        rotCara = 0.0f;
        alphaAct = 1.0f;
        alphaDest = 0.0f;
        animCara = 0;

        if (caraReac != -1 && caraReac != caraAct)
        {
            int sig = caraReac;
            caraReac = -1;
            cambEx(sig, 1.4f);
        }
    }
}

int esCon(nodo *origen, nodo *destino)
{
    if (origen == NULL || destino == NULL) return 0;
    for (ady *aux = origen->lay; aux != NULL; aux = aux->sig)
    {
        if (aux->a == destino) return 1;
    }
    return 0;
}

tri *genTriCara(nodo *cara)
{
    tri *lista = NULL;
    tri *ultimo = NULL;

    for (nodo *a = cara; a != NULL; a = a->sig)
    {
        for (nodo *b = a->sig; b != NULL; b = b->sig)
        {
            if (!esCon(a, b) && !esCon(b, a)) continue;

            for (nodo *c = b->sig; c != NULL; c = c->sig)
            {
                int ab = esCon(a, b) || esCon(b, a);
                int bc = esCon(b, c) || esCon(c, b);
                int ca = esCon(c, a) || esCon(a, c);

                if (ab && bc && ca)
                {
                    float cruz = (b->posAct.x - a->posAct.x) * (c->posAct.y - a->posAct.y)
                               - (b->posAct.y - a->posAct.y) * (c->posAct.x - a->posAct.x);

                    tri *nuevo = malloc(sizeof(tri));
                    if (nuevo == NULL) continue;

                    nuevo->v1 = a;
                    nuevo->v2 = (cruz >= 0.0f) ? b : c;
                    nuevo->v3 = (cruz >= 0.0f) ? c : b;
                    nuevo->normal = (Vector3){ 0.0f, 0.0f, 1.0f };
                    nuevo->sig = NULL;

                    if (lista == NULL) lista = nuevo;
                    else ultimo->sig = nuevo;
                    ultimo = nuevo;
                }
            }
        }
    }
    return lista;
}

void libTri(tri *lista)
{
    while (lista != NULL)
    {
        tri *aux = lista;
        lista = lista->sig;
        free(aux);
    }
}

void caraCalUV(nodo *cara)
{
    if (cara == NULL) return;

    float minX = 1e30f, maxX = -1e30f;
    float minY = 1e30f, maxY = -1e30f;

    for (nodo *n = cara; n != NULL; n = n->sig)
    {
        if (n->posAct.x < minX) minX = n->posAct.x;
        if (n->posAct.x > maxX) maxX = n->posAct.x;
        if (n->posAct.y < minY) minY = n->posAct.y;
        if (n->posAct.y > maxY) maxY = n->posAct.y;
    }

    float rangoX = (maxX - minX > 0.0001f) ? (maxX - minX) : 1.0f;
    float rangoY = (maxY - minY > 0.0001f) ? (maxY - minY) : 1.0f;

    for (nodo *n = cara; n != NULL; n = n->sig)
    {
        n->uv.x = (n->posAct.x - minX) / rangoX;
        n->uv.y = 1.0f - ((n->posAct.y - minY) / rangoY);
    }
}

void caraRecalNor(nodo *cara, tri *tris)
{
    if (cara == NULL || tris == NULL) return;

    for (nodo *n = cara; n != NULL; n = n->sig)
        n->normal = (Vector3){ 0.0f, 0.0f, 0.0f };

    for (tri *t = tris; t != NULL; t = t->sig)
    {
        Vector3 u = Vector3Subtract(t->v2->posAct, t->v1->posAct);
        Vector3 w = Vector3Subtract(t->v3->posAct, t->v1->posAct);
        Vector3 n = Vector3CrossProduct(u, w);

        if (n.z < 0.0f) n = Vector3Negate(n);

        t->normal = Vector3Normalize(n);

        t->v1->normal = Vector3Add(t->v1->normal, t->normal);
        t->v2->normal = Vector3Add(t->v2->normal, t->normal);
        t->v3->normal = Vector3Add(t->v3->normal, t->normal);
    }

    for (nodo *n = cara; n != NULL; n = n->sig)
    {
        if (Vector3LengthSqr(n->normal) > 0.00001f)
            n->normal = Vector3Normalize(n->normal);
        else
            n->normal = (Vector3){ 0.0f, 0.0f, 1.0f };
    }
}

//Reacciones del rostro
void reacExpr(int indice)
{
    if (indice < 0 || indice >= 4) return;
    if (indice == caraAct && !animCara)
    {
        caraReac = -1;
        return;
    }

    if (animCara)
    {
        // Si ya está girando hacia otra cara, guarda esta como siguiente en cola
        if (indice != caraDest)
            caraReac = indice;
    }
    else
    {
        cambEx(indice, 1.4f);
        caraReac = -1;
    }
}

void evaPunt(void)
{
    int objetivo = 0;

    if (game_over)
    {
        int jugadorGana = (puntuacion <= 21) && (puntuacion > casa || casa > 21);
        objetivo = jugadorGana ? 3 : 2; // Eenojo , Burla
    }
    else
    {
        if (puntuacion >= 20)
            objetivo = 3; // Enojado
        else if (puntuacion >= 16)
            objetivo = 1; // Nervioso
        else
            objetivo = 0; // Calmado
    }

    reacExpr(objetivo);
}

void ambiente(void)
{
    Color colorPared = (Color){ 10, 10, 14, 255 };
    Color colorTecho = (Color){ 6, 6, 9, 255 };
    Color colorPiso  = (Color){ 8, 7, 10, 255 };

    //Paredes
    DrawCube((Vector3){ 0.0f, -2.15f, 2.5f }, 12.0f, 0.2f, 14.0f, colorPiso);
    DrawCube((Vector3){ 0.0f,  2.60f, 2.5f }, 12.0f, 0.2f, 14.0f, colorTecho);
    DrawCube((Vector3){ 0.0f,  0.20f, -4.5f }, 12.0f, 5.0f, 0.2f, colorPared);
    DrawCube((Vector3){ 0.0f,  0.20f,  9.5f }, 12.0f, 5.0f, 0.2f, colorPared);
    DrawCube((Vector3){ -6.0f, 0.20f,  2.5f }, 0.2f, 5.0f, 14.0f, colorPared);
    DrawCube((Vector3){  6.0f, 0.20f,  2.5f }, 0.2f, 5.0f, 14.0f, colorPared);

    //Lámpara
    DrawCylinderEx(
        (Vector3){ posLamp.x, posLamp.y + 0.20f, posLamp.z },
        (Vector3){ posLamp.x, posLamp.y, posLamp.z },
        0.07f, 0.34f, 20, (Color){ 28, 30, 36, 255 }
    );

    //Foco
    DrawSphere((Vector3){ posLamp.x, posLamp.y - 0.02f, posLamp.z }, 0.08f, (Color){ 255, 245, 210, 255 });

    //Haz de luz
    Vector3 dirNorm = Vector3Normalize(dirLampara);
    float alturaHaz = 2.22f;
    float radioBase = tanf(26.0f * DEG2RAD) * alturaHaz;
    Vector3 punta = { posLamp.x, posLamp.y - 0.03f, posLamp.z };
    Vector3 baseCentro = Vector3Add(punta, Vector3Scale(dirNorm, alturaHaz));

    rlDisableBackfaceCulling();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);

    int lados = 32;
    rlBegin(RL_TRIANGLES);
        for (int i = 0; i < lados; i++)
        {
            float a1 = (2.0f * PI * i) / lados;
            float a2 = (2.0f * PI * (i + 1)) / lados;

            Vector3 p1 = { baseCentro.x + cosf(a1) * radioBase, baseCentro.y, baseCentro.z + sinf(a1) * radioBase };
            Vector3 p2 = { baseCentro.x + cosf(a2) * radioBase, baseCentro.y, baseCentro.z + sinf(a2) * radioBase };

            rlColor4ub(255, 232, 180, 34);
            rlVertex3f(punta.x, punta.y, punta.z);
            rlColor4ub(255, 232, 180, 0);
            rlVertex3f(p1.x, p1.y, p1.z);
            rlColor4ub(255, 232, 180, 0);
            rlVertex3f(p2.x, p2.y, p2.z);

            rlColor4ub(255, 238, 195, 45);
            rlVertex3f(baseCentro.x, baseCentro.y + 0.005f, baseCentro.z);
            rlColor4ub(255, 238, 195, 0);
            rlVertex3f(p2.x, p2.y + 0.005f, p2.z);
            rlColor4ub(255, 238, 195, 0);
            rlVertex3f(p1.x, p1.y + 0.005f, p1.z);
        }
    rlEnd();

    EndBlendMode();
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
}

void dibujarControles(void)
{
    int ancho = 235;
    int alto = 150;
    int x = vent[0] - ancho - 16;
    int y = 16;

    DrawRectangle(x, y, ancho, alto, (Color){ 10, 10, 15, 200 });
    DrawRectangleLines(x, y, ancho, alto, (Color){ 185, 155, 95, 255 });

    DrawText("CONTROLES", x + 12, y + 10, 14, (Color){ 215, 180, 110, 255 });
    DrawText("[ESPACIO] Pedir carta", x + 12, y + 32, 14, RAYWHITE);
    DrawText("[T] Plantarse", x + 12, y + 50, 14, RAYWHITE);
    DrawText("[E] Cerrar dialogo", x + 12, y + 68, 14, RAYWHITE);
    DrawText("[R] Reiniciar partida", x + 12, y + 86, 14, RAYWHITE);
    DrawText("[Flechas] Mover camara", x + 12, y + 104, 14, RAYWHITE);
    DrawText("[ESC] Salir", x + 12, y + 122, 14, RAYWHITE);
}

void mostrarDialogo(float dt)
{
    static int estadoAnt = -1;
    static float charsVis = 0.0f;
    static char texto[256] = "";

    int estado = 0;

    if (game_over)
    {
        if (puntuacion > 21)
            estado = 4;
        else if (puntuacion == 21 && casa < 21)
            estado = 8;
        else if ((puntuacion > casa && puntuacion <= 21) || (casa > 21 && puntuacion <= 21))
            estado = 5;
        else if (puntuacion == casa)
            estado = 6;
        else
            estado = 7;
    }
    else
    {
        if (puntuacion == 21 && casa < 17)
            estado = 3;
        else if (puntuacion >= 19 && casa < 17)
            estado = 2;
        else if (puntuacion >= 16 && casa < 17)
            estado = 1;
        else if (puntuacion == 21 && casa >= 17)
            estado = 3;
        else if (puntuacion >= 19 && casa >= 17)
            estado = 9;
        else if (puntuacion >= 16 && casa >= 17)
            estado = 10;
        else
            estado = 0;
    }

    if (estado != estadoAnt)
    {
        estadoAnt = estado;
        charsVis = 0.0f;
        verDialogo = 1; // Vuelve a mostrar el cuadro cuando cambia la situacion

        switch (estado)
        {
            case 0: strcpy(texto, "Has oido de los segundos lugares?, con algo de suerte, este solo sera transitorio."); break;
            case 1: strcpy(texto, "Le apuestas a tu suerte o a la mia?"); break;
            case 2: strcpy(texto, "El que no arriesga no gana..."); break;
            case 3: strcpy(texto, "Te alegras como si el empate no existiese."); break;
            case 4: strcpy(texto, "Tarde o temprano pasa, la cautela apremia."); break;
            case 5: strcpy(texto, "La victoria no es costumbre."); break;
            case 6: strcpy(texto, "Lo siento, pero la casa siempre gana."); break;
            case 7: strcpy(texto, "La victoria no es costumbre, pero mi derrota es improbable."); break;
            case 8: strcpy(texto, "Cuanto tiempo seguiras mirando?, siguiente ronda, YA!"); break;
            case 9: strcpy(texto, "La casa se planta y la suerte te engancha..."); break;
            case 10: strcpy(texto, "Puedes rendirte aqui o perder en un rato."); break;
        }
    }

    int len = (int)strlen(texto);
    if (charsVis < (float)len)
    {
        charsVis += dt * 38.0f;
        if (charsVis > (float)len) charsVis = (float)len;
    }

    if (!verDialogo) return;

    int margenX = 40;
    int altoCaja = 92;
    int posY = vent[1] - altoCaja - 16;
    int anchoCaja = vent[0] - (margenX * 2);
    int padX = 16;
    int anchoMax = anchoCaja - (padX * 2);
    int tamFuente = 18;

    DrawRectangle(margenX, posY, anchoCaja, altoCaja, (Color){ 10, 10, 15, 225 });
    DrawRectangleLines(margenX, posY, anchoCaja, altoCaja, (Color){ 185, 155, 95, 255 });
    DrawText("CRUPIER", margenX + padX, posY + 10, 14, (Color){ 215, 180, 110, 255 });
    DrawText("[E] Cerrar", margenX + anchoCaja - 82, posY + 10, 12, GRAY);

    const char *visible = TextSubtext(texto, 0, (int)charsVis);
    char copia[256];
    strncpy(copia, visible, sizeof(copia) - 1);
    copia[sizeof(copia) - 1] = '\0';

    int cursorX = margenX + padX;
    int cursorY = posY + 32;
    int anchoEspacio = MeasureText(" ", tamFuente);

    char *palabra = strtok(copia, " ");
    while (palabra != NULL)
    {
        int anchoPalabra = MeasureText(palabra, tamFuente);
        if (cursorX + anchoPalabra > margenX + padX + anchoMax)
        {
            cursorX = margenX + padX;
            cursorY += tamFuente + 4;
        }
        DrawText(palabra, cursorX, cursorY, tamFuente, RAYWHITE);
        cursorX += anchoPalabra + anchoEspacio;
        palabra = strtok(NULL, " ");
    }
}