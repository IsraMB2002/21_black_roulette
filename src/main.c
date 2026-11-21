//  gcc raylib_game.c -o tearpots -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 && ./tearpots

#include <raylib.h>
#include <rlgl.h>
#include <stdio.h>
#include <stdlib.h>
#include <raymath.h>
#include <math.h>

int puntuacion = 0;
int vidas = 3;
int game_over = 0;

int vent[] = {800,450};

float ang_c[] = {33.33f,1.0f,0.0f,0.0f};

Model CreateCardModel(Model source, int cardIndex, Matrix transform);
void UnloadCardModel(Model *card);

int main(int argc, char const *argv[])
{
    InitWindow(vent[0], vent[1], "21 Black Roulette");
    SetTargetFPS(60);

    Image im_esc = LoadImage("../re/esc_deals.png");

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

    Vector3 masop = {(mesp.x-0.77f), (mesp.y+1.15f), (mesp.z*0.95f)};
    Model maso = LoadModel("../re/playing_cards.glb");

    if (maso.meshCount == 0)
    {
        printf("Error al cargar el modelo\n");
        CloseWindow();
        return 1;
    }

    Model cartas[55] = { 0 };

    for (int i = 0; i < 55; i++)
    {
        cartas[i] = CreateCardModel(maso, i, MatrixTranslate(masop.x,masop.y,masop.z));

        if (cartas[i].meshCount == 0)
        {
            printf("Error al crear carta %d\n", i);
        }
    }

    Camera3D camara = { 0 };
    camara.position   = (Vector3){ 0.0f, 0.0f, 6.0f };
    camara.target     = (Vector3){ 0.0f, 0.0f, 0.0f };
    camara.up         = (Vector3){ 0.0f, 1.0f, 0.0f };
    camara.fovy       = 50.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        if (!game_over)
        {
            if (vidas <= 0) game_over = 1;
        }
        else if (IsKeyPressed(KEY_R))
        {
            vidas = 3;
            puntuacion = 0;
            game_over = 0;
        }
        else if (IsKeyPressed(KEY_ESCAPE))
        {
            break;
        }

        BeginDrawing();
            
            ClearBackground(RAYWHITE);

            DrawTexturePro(
                tx_esc,
                (Rectangle){0, 0, (float)tx_esc.width, (float)tx_esc.height},
                (Rectangle){0, 0, (float)GetScreenWidth(), (float)GetScreenHeight()},
                (Vector2){0, 0},
                0.0f,
                WHITE
            );


            BeginMode3D(camara);
                rlPushMatrix();
                    DrawModel(cartas[11],masop,0.045f,WHITE);
                rlPopMatrix();

                DrawModel(mes_mod,mesp,1.0f,WHITE);
                
            EndMode3D();

            DrawText(TextFormat("Puntuacion: %d", puntuacion), 20, 20, 20, DARKGRAY);
            DrawText(TextFormat("Vidas: %d", vidas), 20, 50, 20, RED);
            if (game_over)
            {
                DrawText("GAME OVER - Presiona R para reiniciar", 190, 200, 22, MAROON);
            }

        EndDrawing();
        ang_c[0]++;
    }

    UnloadTexture(tx_esc);
    UnloadModel(maso);
    UnloadModel(mes_mod);
    CloseWindow();
    return 0;
}

//Obtener modelos individuales de las cartas
Model CreateCardModel(Model source, int cardIndex, Matrix transform)
{
    Model card = { 0 };

    if (cardIndex < 0 || cardIndex >= 55) return card;

    int surface = cardIndex * 2;
    int outline = surface + 1;

    if (outline >= source.meshCount) return card;

    // Reservar memoria para dos mallas
    card.meshes = malloc(2 * sizeof(Mesh));

    // Reservar memoria para dos materiales
    card.materials = malloc(2 * sizeof(Material));

    // Relacionar cada malla con su material
    card.meshMaterial = malloc(2 * sizeof(int));

    if (!card.meshes || !card.materials || !card.meshMaterial)
    {
        free(card.meshes);
        free(card.materials);
        free(card.meshMaterial);

        return (Model){ 0 };
    }

    // Copiar las mallas (comparten los recursos GPU originales)
    card.meshes[0] = source.meshes[surface];
    card.meshes[1] = source.meshes[outline];

    // Obtener los índices de materiales originales
    int matSurface = source.meshMaterial[surface];
    int matOutline = source.meshMaterial[outline];

    // Copiar los materiales
    card.materials[0] = source.materials[matSurface];
    card.materials[1] = source.materials[matOutline];

    // Asociar las mallas con sus materiales locales
    card.meshMaterial[0] = 0;
    card.meshMaterial[1] = 1;

    card.meshCount = 2;
    card.materialCount = 2;

    // Transformación inicial
    card.transform = transform;

    return card;
}


// Liberar solamente la memoria reservada para el modelo individual.
// NO liberar mallas GPU ni texturas: pertenecen al modelo original.
void UnloadCardModel(Model *card)
{
    if (card == NULL) return;

    free(card->meshes);
    free(card->materials);
    free(card->meshMaterial);

    *card = (Model){ 0 };
}

