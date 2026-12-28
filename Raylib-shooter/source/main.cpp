#ifndef NDEBUG
#include <vld.h> 
#endif
#include <vector>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <ctime>
#include "raylib.h"

// --- INIT ---

const int screenWidth = 800;
const int screenHeight = 600;

const float gravedad = 500.0f;
float suelo = 550.0f;

Vector2 jugadorPos = { 80, 510 };
float jugadorAncho = 55;
float jugadorAlto = 65;

enum class TipoEnemigo
{
    Picador, // Triangular
    Rastrero, // Cuadrado
    Botador     // Circular
};

class proyectil {

public: Vector2 posicion; Vector2 velocidad; bool activo; float radio;

      proyectil()
      {
          posicion = { 0,0 };
          velocidad = { 0,0 };
          radio = 10.0f;
          activo = false;
      }

      void disparo(Vector2 origen, float angulo, float potenciainicial)
      {
          float radianes = angulo * DEG2RAD;
          posicion = origen;

          velocidad.x = cosf(radianes) * potenciainicial;
          velocidad.y = -sinf(radianes) * potenciainicial;

          activo = true;
      }

      void Update(float dt)
      {
          if (!activo) return;

          //Tiro oblicuo
          posicion.x += velocidad.x * dt;
          posicion.y += velocidad.y * dt;
          velocidad.y += gravedad * dt;

          if (posicion.x > screenWidth ||
              posicion.x < 0 ||
              posicion.y +radio > suelo ||
              posicion.y < 0)
          {
              activo = false;
          }
      }

      void Draw() const
      {
          if (!activo)
              return;

          DrawCircleV(posicion, radio, YELLOW);
          DrawCircleLines((int)posicion.x, (int)posicion.y, radio, ORANGE);
      }
};

class enemigo
{
public:

    Rectangle rect;
    Vector2 velocidad;
    TipoEnemigo tipo;
    bool activo;

    enemigo(float x, float y, TipoEnemigo tipoenemigo)
    {
        rect = { x, y, 40.0f, 40.0f };
        velocidad = { 0,0 };
        tipo = tipoenemigo;
        activo = true;

        if (tipo == TipoEnemigo::Picador) {
            velocidad.y = 40.0f;
        }
        else if (tipo == TipoEnemigo::Rastrero)
        {
            velocidad.x = -140.0f;
        }
        else if (tipo == TipoEnemigo::Botador)
        {
            velocidad.x = -110.0f;
            velocidad.y = 0.0f;
        }
    }

    Vector2 Centro() const
    {
        return { rect.x + rect.width * 0.5f, rect.y + rect.height * 0.5f };
    }

    bool Update(float dt)
    {
        if (!activo) return false;

        if (tipo == TipoEnemigo::Picador)
        {
            velocidad.y += gravedad * 0.35f * dt;
            rect.y += velocidad.y * dt;
        }
        else if (tipo == TipoEnemigo::Rastrero)
        {
            rect.x += velocidad.x * dt;
        }
        else if (tipo == TipoEnemigo::Botador)
        {
            rect.x += velocidad.x * dt;
            velocidad.y += gravedad * dt;
            rect.y += velocidad.y * dt;

            if (rect.y + rect.height >= suelo)
            {
                rect.y = suelo - rect.height;
                velocidad.y = -velocidad.y * 0.78f;
            }
        }

        if (rect.y > screenHeight ||
            rect.x + rect.width < 0.0f ||
            rect.x > screenWidth)
        {
            activo = false;
            return true; 
        }

        return false;
    }

    void Draw(Texture2D Texpicador, Texture2D Texrastrero, Texture2D Texbotador) const
    {
        if (!activo) return;
        Texture2D tex = { 0 };
        if (tipo == TipoEnemigo::Picador) tex = Texpicador;
        else if (tipo == TipoEnemigo::Rastrero) tex = Texrastrero;
        else if (tipo == TipoEnemigo::Botador) tex = Texbotador;

        if (tex.id > 0)
        {
            Rectangle source = { 0.0f, 0.0f, (float)tex.width, (float)tex.height };
            DrawTexturePro(tex, source, rect, { 0.0f, 0.0f }, 0.0f, WHITE);
            return;
        }

        if (tipo == TipoEnemigo::Rastrero)
        {
            DrawRectangleRec(rect, MAROON);
            DrawRectangleLinesEx(rect, 2.0f, RAYWHITE);
        }
        else if (tipo == TipoEnemigo::Botador)
        {
            Vector2 c = Centro();
            float r = rect.width * 0.5f;
            DrawCircleV(c, r, SKYBLUE);
            DrawCircleLines((int)c.x, (int)c.y, r, RAYWHITE);
        }
        else if (tipo == TipoEnemigo::Picador)
        {
            Vector2 v1 = { rect.x, rect.y };
            Vector2 v2 = { rect.x + rect.width * 0.5f, rect.y + rect.height };
            Vector2 v3 = { rect.x + rect.width, rect.y };
            DrawTriangle(v1, v2, v3, LIME);
            DrawTriangleLines(v1, v2, v3, DARKGREEN);
        }
    }
};

struct GameState
{
    float angulo = 45.0f;
    float potencia = 450.0f;
    int puntos = 0;
    int vidas = 3;
    int VidaExtra = 400;
    Color texto = RAYWHITE;

    proyectil bala;
    std::vector<enemigo> enemigos;
    float timerspawn = 0.0f;
    float intervalospawn = 1.6f;

    // --- Texturas del jugador ---
    Texture2D jugadoridle{};
    Texture2D jugadordispara{};
    float shoottimer = 0.0f;

    // --- Texturas de enemigos ---
    Texture2D Texpicador{};
    Texture2D Texrastrero{};
    Texture2D Texbotador{};
};

static TipoEnemigo SelectRandom()
{
    int r = rand() % 3;
    if (r == 0) return TipoEnemigo::Picador;
    if (r == 1) return TipoEnemigo::Rastrero;
    return TipoEnemigo::Botador;
}

static void SpawnEnemy(std::vector<enemigo>& enemigos)
{
    TipoEnemigo tipo = SelectRandom();
    float x = 0.0f;
    float y = 0.0f;

    if (tipo == TipoEnemigo::Picador)
    {
        x = (float)(rand() % (screenWidth - 260) + 200);
        y = 10.0f;
    }
    else if (tipo == TipoEnemigo::Rastrero)
    {
        x = (float)screenWidth - 10.0f;
        y = suelo - 40.0f;
    }
    else
    {
        x = (float)screenWidth - 10.0f;
        y = (float)(rand() % 180 + 80);
    }
    enemigos.emplace_back(x, y, tipo);
}

static bool ColisionaBalaEnemigo(const proyectil& bala, const enemigo& ene)
{
    if (!bala.activo || !ene.activo) return false;

    Vector2 centro = ene.Centro();
    float radioEnemigo = ene.rect.width * 0.5f;

    switch (ene.tipo)
    {
    case TipoEnemigo::Botador:
        return CheckCollisionCircles(bala.posicion, bala.radio, centro, radioEnemigo);

    case TipoEnemigo::Rastrero:
        return CheckCollisionCircleRec(bala.posicion, bala.radio, ene.rect);

    case TipoEnemigo::Picador:
    {
        Vector2 v1 = { ene.rect.x, ene.rect.y };
        Vector2 v2 = { ene.rect.x + ene.rect.width * 0.5f, ene.rect.y + ene.rect.height };
        Vector2 v3 = { ene.rect.x + ene.rect.width, ene.rect.y };

        return CheckCollisionPointTriangle(bala.posicion, v1, v2, v3) ||
            CheckCollisionCircleRec(bala.posicion, bala.radio, { ene.rect.x + 6, ene.rect.y, ene.rect.width - 12, ene.rect.height });
    }
    }

    return false;
}

static void DibujarMira(Vector2 origen, float angulogrados, float potenciaActual) // Mira segun trayecto de la bala
{
    float rad = angulogrados * DEG2RAD;
    Vector2 pos = origen;
    Vector2 vel = {
        cosf(rad) * potenciaActual,
        -sinf(rad) * potenciaActual
    };

    const float dtSim = 1.0f / 60.0f;
    const int maxPasos = 400; 
    Vector2 prev = pos;

    for (int i = 0; i < maxPasos; i++)
    {
        pos.x += vel.x * dtSim;
        pos.y += vel.y * dtSim;
        vel.y += gravedad * dtSim;

    
        if (i % 3 == 0)
        {
            DrawLineV(prev, pos, GOLD);
            DrawCircleV(pos, 2.0f, YELLOW);
        }

   
        if (pos.x >= screenWidth || pos.x <= 0.0f ||
            pos.y >= suelo || pos.y <= 0.0f)
        {
            DrawCircleV(pos, 5.0f, ORANGE); 
            break;
        }

        prev = pos;
    }
}

void Init(GameState& state)
{
    InitWindow(screenWidth, screenHeight, "Operacion: Furia Cinetica");
    SetTargetFPS(60);
    srand((unsigned int)time(NULL));

    state = GameState{};
    state.jugadoridle = LoadTexture("idlesprite.png");
    state.jugadordispara = LoadTexture("shootsprite.png");
    state.Texpicador = LoadTexture("picador.png");
    state.Texrastrero = LoadTexture("rastrero.png");
    state.Texbotador = LoadTexture("botador.png");
    SpawnEnemy(state.enemigos);
}
// --- EVENT ---
void Event(GameState& state, float dt)
{
    if (state.vidas > 0)
    {
        if (IsKeyDown(KEY_UP))    state.angulo = std::min(85.0f, state.angulo + 60.0f * dt);
        if (IsKeyDown(KEY_DOWN))  state.angulo = std::max(5.0f, state.angulo - 60.0f * dt);
        if (IsKeyDown(KEY_RIGHT)) state.potencia = std::min(900.0f, state.potencia + 350.0f * dt);
        if (IsKeyDown(KEY_LEFT))  state.potencia = std::max(180.0f, state.potencia - 350.0f * dt);

        if (IsKeyPressed(KEY_SPACE) && !state.bala.activo)
        {
            Vector2 origenDisparo = {
                jugadorPos.x + jugadorAncho * 0.5f,
                jugadorPos.y + 10.0f
            };
            state.bala.disparo(origenDisparo, state.angulo, state.potencia);
            state.shoottimer = 0.5f;
        }
    }
    else if (IsKeyPressed(KEY_R)) // Reinicio
    {
        state.angulo = 45.0f;
        state.potencia = 450.0f;
        state.puntos = 0;
        state.vidas = 3;
        state.VidaExtra = 400;
        state.texto = RAYWHITE;
        state.bala = proyectil{};
        state.enemigos.clear();
        state.timerspawn = 0.0f;
        state.shoottimer = 0.0f;
    }
}
// --- FRAME ---
void Frame(GameState& state, float dt)
{
    if (state.vidas <= 0) return;
    else if (IsKeyPressed(KEY_R))
    {
        state.angulo = 45.0f;
        state.potencia = 450.0f;
        state.puntos = 0;
        state.vidas = 3;
        state.VidaExtra = 400;
        state.texto = RAYWHITE;
        state.bala = proyectil{};
        state.enemigos.clear();
        state.timerspawn = 0.0f;
        state.shoottimer = 0.0f;
    }
    
    if (state.shoottimer > 0.0f)
    {
        state.shoottimer -= dt;
        if (state.shoottimer < 0.0f) state.shoottimer = 0.0f;
    }

    state.timerspawn += dt;
    if (state.timerspawn >= state.intervalospawn)
    {
        state.timerspawn = 0.0f;
        SpawnEnemy(state.enemigos);
    }
    state.bala.Update(dt);

    for (auto& ene : state.enemigos)
    {
        if (ene.Update(dt) && state.vidas > 0)
        {
            state.vidas--;
        }
    }

    for (auto& ene : state.enemigos)
    {
        if (ColisionaBalaEnemigo(state.bala, ene))
        {
            ene.activo = false;
            state.bala.activo = false;
            state.puntos += 100;

            while (state.puntos >= state.VidaExtra)
            {
                state.vidas++;
                state.VidaExtra += 400;
            }
            break;
        }
    }

    state.enemigos.erase(
        std::remove_if(state.enemigos.begin(), state.enemigos.end(),
            [](const enemigo& e) { return !e.activo; }),
        state.enemigos.end()
    );
}
// --- DRAW ---
void Draw(const GameState& state, Texture2D Texpicador, Texture2D Texrastrero, Texture2D Texbotador)
{
    
    BeginDrawing();
    ClearBackground(DARKBLUE);

    DrawRectangle(0, (int)suelo, screenWidth, screenHeight - (int)suelo, DARKGREEN);
    DrawLine(0, (int)suelo, screenWidth, (int)suelo, GREEN);

    Rectangle jugadorRect = { jugadorPos.x, jugadorPos.y, jugadorAncho, jugadorAlto };
    bool disparando = (state.shoottimer > 0.0f && state.jugadordispara.id > 0);
    Texture2D texActual = disparando ? state.jugadordispara : state.jugadoridle;

    if (texActual.id > 0)
    {
        Rectangle source = { 0.0f, 0.0f, (float)texActual.width, (float)texActual.height };
        DrawTexturePro(texActual, source, jugadorRect, { 0.0f, 0.0f }, 0.0f, WHITE);
    }
    else
    {
        DrawRectangleRec(jugadorRect, DARKBLUE);
        DrawRectangleLinesEx(jugadorRect, 2.0f, RAYWHITE);
    }

    DibujarMira({ jugadorPos.x + jugadorAncho * 0.5f, jugadorPos.y + 10.0f }, state.angulo, state.potencia);

    state.bala.Draw();
    for (const auto& ene : state.enemigos)
    {
        ene.Draw(Texpicador, Texrastrero, Texbotador);
    }

    // --- HUD --- 
    DrawRectangle(10, 10, 260, 118, Color{ 20, 18, 45, 190 });
    DrawText(TextFormat("Angulo: %.1f deg", state.angulo), 20, 18, 20, state.texto);
    DrawText(TextFormat("Potencia: %.0f", state.potencia), 20, 44, 20, state.texto);
    DrawText(TextFormat("Puntos: %d", state.puntos), 20, 70, 20, GOLD);
    DrawText(TextFormat("Vidas: %d", state.vidas), 20, 96, 20, state.vidas > 1 ? GREEN : RED);
    DrawText("Flechas: Apuntar/Potencia | SPACE: Disparar", 360, 18, 18, RAYWHITE);
    DrawText("R: Reiniciar", 360, 44, 18, RAYWHITE);

    if (state.vidas <= 0)
    {
        DrawRectangle(0, 0, screenWidth, screenHeight, Color{ 0, 0, 0, 160 });
        DrawText("GAME OVER", screenWidth / 2 - 120, screenHeight / 2 - 40, 44, RED);
        DrawText(TextFormat("Puntaje final: %d", state.puntos), screenWidth / 2 - 110, screenHeight / 2 + 15, 24, RAYWHITE);
        DrawText("Presiona R para reiniciar", screenWidth / 2 - 135, screenHeight / 2 + 52, 22, GOLD);
    }
    EndDrawing();
}
// --- UNLOAD ---
void Unload(GameState& state)
{
    if (state.jugadoridle.id > 0) UnloadTexture(state.jugadoridle);
    if (state.jugadordispara.id > 0) UnloadTexture(state.jugadordispara);
    if (state.Texpicador.id > 0) UnloadTexture(state.Texpicador);
    if (state.Texrastrero.id > 0) UnloadTexture(state.Texrastrero);
    if (state.Texbotador.id > 0) UnloadTexture(state.Texbotador);
    CloseWindow();
}
// --- LOOP ---
int main(void)
{
    GameState state;
    Init(state);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        Event(state, dt);
        Frame(state, dt);
        Draw(state, state.Texpicador, state.Texrastrero, state.Texbotador);
    }

    Unload(state);
    return 0;
}