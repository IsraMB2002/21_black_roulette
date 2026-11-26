//  gcc raylib_game.c -o tearpots -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./tearpots

#include <raylib.h>
#include <rlgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <raymath.h>
#include <math.h>

int puntuacion = 0;
int casa = 0;
int game_over = 0;
int salir = 0;

float velocidadCamara = 0.03f;

float yaw = 0.0f;
float pitch = 0.0f;
float distanciaCamara = 4.0f;

int vent[] = {800,450};

float ang_c[] = {33.33f,1.0f,0.0f,0.0f};

//Variables de la mano
int nmano = 0;
Model mano[11] = { 0 };

int ndeal = 0;
Model deal[11] = { 0 };

int dic[] = {2,3,4,5,6,7,8,9,10,10,10,10,1};

Model CreateCardModel(Model source, int cardIndex, Vector3 op);
void UnloadCardModel(Model *card);
void inputs(Camera3D *camara, Model cartas[]);
void genMan(Model cartas[], int mano_t);

int main(int argc, char const *argv[])
{
    InitWindow(vent[0], vent[1], "21 Black Roulette");
    SetTargetFPS(60);

    Image im_esc = LoadImage("../re/escenario.png");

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
    Model mes_mod = LoadModel("../re/blackjack_table.glb");

    if (mes_mod.meshCount == 0)
    {
        printf("Error al cargar el modelo\n");
        CloseWindow();
        return 1;
    }

    Vector3 man_jug = {(mesp.x), (mesp.y+1.14f), (mesp.z+0.40f)};

    Vector3 man_deal = {(mesp.x-0.35f), (mesp.y+1.14f), (mesp.z-0.40f)};

    Model cartas = LoadModel("../re/playing_cards.glb");

    if (cartas.meshCount == 0)
    {
        printf("Error al cargar el modelo\n");
        CloseWindow();
        return 1;
    }

    Model maso[55] = { 0 };

    for (int i = 0; i < 55; i++)
    {
        maso[i] = CreateCardModel(cartas, i, man_jug);

        if (maso[i].meshCount == 0)
        {
            printf("Error al crear carta %d\n", i);
        }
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
            while (ndeal < 2)
            {
                genMan(maso,0);
            }
        }
        
        inputs(&camara, maso);

        BeginDrawing();
            
            ClearBackground(RAYWHITE);

            //DrawTexturePro(tx_esc,(Rectangle){0, 0, (float)tx_esc.width, (float)tx_esc.height},(Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},(Vector2){0, 0},0.0f,WHITE);

            BeginMode3D(camara);
                DrawModel(mes_mod,mesp,1.0f,WHITE);
                for (int i = 0; i < ndeal; i++)
                {
                    rlPushMatrix();
                        DrawModel(deal[i], (Vector3){man_deal.x+(0.075*i),man_deal.y,man_deal.z}, 0.045f, WHITE);
                    rlPopMatrix();
                }
                for (int i = 0; i < nmano; i++)
                {
                    rlPushMatrix();
                        DrawModel(mano[i], (Vector3){man_jug.x+(0.075*i),man_jug.y,man_jug.z}, 0.045f, WHITE);
                    rlPopMatrix();
                }
            EndMode3D();

            DrawText(TextFormat("Puntuacion: %d", puntuacion), 20, 20, 20, DARKGRAY);
            DrawText(TextFormat("Casa: %d", casa), 20, 50, 20, RED);
            if (game_over)
            {
                if ((puntuacion > casa && puntuacion < 21) || (casa > 21 && puntuacion < 21))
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
    for (int i = 0; i < 55; i++)
    {
        UnloadCardModel(&maso[i]);
    }
    UnloadModel(cartas);
    UnloadModel(mes_mod);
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

        // Reiniciar GPU antes de subir la malla
        mesh->vaoId = 0;
        mesh->vboId = NULL;
    }

    // Subir las dos mallas a GPU
    for (int m = 0; m < 2; m++)
    {
        UploadMesh(&card.meshes[m], false);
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
    if (card == NULL || card->meshes == NULL) return;

    for (int i = 0; i < card->meshCount; i++)
    {
        UnloadMesh(card->meshes[i]);
    }

    free(card->meshes);
    free(card->materials);
    free(card->meshMaterial);

    *card = (Model){ 0 };
}

void genMan(Model cartas[], int mano_t)
{
    int numero = 0 + rand() % (13 - 0);

    printf("Numero aleatorio: %d\n", numero);
    switch (mano_t)
    {
    case 0:
        deal[ndeal] = cartas[numero];
        ndeal++;
        casa += dic[numero];
        break;
    case 1:
        mano[nmano] = cartas[numero];
        nmano++;
        puntuacion += dic[numero];
        break;
    default:
        break;
    }
}

void inputs(Camera3D *camara, Model cartas[])
{
    if (IsKeyPressed(KEY_R))
    {
        for (int i = 0; i < nmano; i++)
        {
            mano[i] = cartas[13];
        }

        for (int i = 0; i < ndeal; i++)
        {
            deal[i] = cartas[13];
        }

        nmano = 0;
        ndeal = 0;
        casa = 0;
        puntuacion = 0;
        game_over = 0;
    }

    if (IsKeyPressed(KEY_ESCAPE))
    {
        salir = 1;
    }

    if (IsKeyPressed(KEY_T))
    {
        while (casa < 17 && casa <21)
        {
            genMan(cartas,0);
        }       

        game_over = 1;
    }

    if (IsKeyPressed(KEY_SPACE) && nmano<11 && game_over == 0)
    {
        genMan(cartas,1);
    }
    
    if (IsKeyDown(KEY_LEFT))
        yaw -= velocidadCamara;

    if (IsKeyDown(KEY_RIGHT))
        yaw += velocidadCamara;

    if (IsKeyDown(KEY_UP))
        pitch += velocidadCamara;

    if (IsKeyDown(KEY_DOWN))
        pitch -= velocidadCamara;

    // Limitar inclinación vertical
    if (pitch > 1.4f) pitch = 1.4f;
    if (pitch < -1.4f) pitch = -1.4f;

    // Calcular dirección de la mirada
    Vector3 direccion = {sinf(yaw) * cosf(pitch),sinf(pitch),-cosf(yaw) * cosf(pitch)};

    // Mantener fija la posición de la cámara
    camara->target = Vector3Add(
        camara->position,
        Vector3Scale(direccion, distanciaCamara)
    );
}